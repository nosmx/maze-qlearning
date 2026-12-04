# Q-Learning Maze Solver

A C++17 console program in which a **tabular Q-learning agent learns the lowest-cost route through a maze** by trial and error. The agent is never shown the map: it only tries moves and sees the rewards it gets back.

CS2 (C++) final project.

## Build and run

From the project root:

```
g++ -std=c++17 -Wall -Wextra -g -Iinclude src/*.cpp -o maze
./maze mazes/small.txt 2000
```

| Argument | Meaning |
|---|---|
| `mazes/small.txt` | The maze file to solve (required) |
| `2000` | The number of training episodes (optional, default 2000) |

To solve a randomly generated maze instead:

```
./maze --generate 21 21            # 21 rows x 21 cols, random seed (printed so you can repeat it)
./maze --generate 21 21 2000 7     # 2000 episodes, seed 7: the same maze every time
```

Rows and columns must be odd numbers from 5 to 51. The generated maze is saved to `output/generated_maze.txt`.

The program prints the learned route, the policy map and a summary, and writes the learning curve to `output/learning_curve.csv`. Run it from the project root so that the `mazes/` and `output/` paths resolve.

To check for memory errors, build with `-fsanitize=address,undefined`. On macOS you can also run `leaks --atExit -- ./maze mazes/small.txt`.

## Example output

`./maze mazes/small.txt`:

```
route:
#######
#S****#
#.###*#
#.#..*#
#.#.#*#
#...#E#
#######

policy:
#######
#>>>>v#
#^###v#
#^#>>v#
#v#^#v#
#>>^#E#
#######

route length: 8 steps
total cost:   7
episodes:     2000
learning curve: output/learning_curve.csv
```

`./maze mazes/mud.txt`: here the agent takes a longer route to avoid the mud (`~`), because it is cheaper:

```
route:
#######
#S~~~~#
#*###.#
#*#***#
#*#*#*#
#***#E#
#######

policy:
#######
#v<>>v#
#v###v#
#v#>>v#
#v#^#v#
#>>^#E#
#######

route length: 12 steps
total cost:   11
episodes:     2000
learning curve: output/learning_curve.csv
```

Going straight along the top row would take 8 steps but cost 15 (4 mud cells at 3 each, plus 3 open cells).

`./maze --generate 11 11 2000 7`: a random maze with loops and some mud:

```
generated a 11x11 maze (seed 7), saved to output/generated_maze.txt

route:
###########
#S**#...#.#
###*#.#.#.#
#***#.#...#
#*###.#####
#***#.....#
###*#####.#
#.#*******#
#.#######*#
#....~...E#
###########

policy:
###########
#>>v#>><#v#
###v#^#v#v#
#v<<#v#>><#
#v###v#####
#>>v#>>>>v#
###v#####v#
#?#>>>>>>v#
#?#######v#
#????????E#
###########

route length: 20 steps
total cost:   23
episodes:     2000
learning curve: output/learning_curve.csv
```

The `?` cells in the bottom-left can only be reached by passing through the exit, and an episode ends at the exit, so the agent never stands on them and has learned nothing there.

Errors are reported with a message and exit code 1:

```
$ ./maze mazes/bad_ragged.txt
invalid maze: mazes/bad_ragged.txt: row 1 has length 8, expected 7

$ ./maze mazes/small.txt 30
agent has not converged: the learned route does not reach the exit (try more episodes)
```

## Maze files

```
#######
#S....#
#.###.#
#.#...#
#.#.#.#
#...#E#
#######
```

| Character | Meaning |
|---|---|
| `#` | Wall |
| `.` | Open cell |
| `~` | Mud (passable, but costs more) |
| `S` | Start (an open cell) |
| `E` | Exit |

A valid maze is rectangular, has exactly one `S` and one `E`, and uses only these characters. A border of walls is not required: moving off the edge of the grid counts as bumping into a wall. Windows line endings and trailing blank lines are accepted.

| File | Purpose |
|---|---|
| `small.txt` | 7×7 maze with a short route (8 steps) and a long route (12 steps) |
| `mud.txt` | Same layout, but the short route goes through mud |
| `no_border.txt` | One row, `S.E`, with no walls around it |
| `bad_no_exit.txt`, `bad_two_starts.txt`, `bad_ragged.txt`, `bad_unknown_char.txt`, `empty.txt` | Invalid mazes, each wrong in exactly one way. Loading any of them throws `MazeFormatError` |

### Random mazes

`MazeGenerator` builds mazes with the **recursive backtracker** algorithm:

1. Start with solid walls. Cells sit at odd coordinates, with walls between them.
2. `carve(r, c)` opens a cell, then visits its unvisited neighbours (two cells away) in random order, knocking down the wall in between and calling itself on each.
3. When a cell has no unvisited neighbours, the call returns, and the **call stack** carries the algorithm back to the previous cell. That's the backtracking.

This gives a *perfect* maze, with exactly one path between any two cells. A perfect maze gives the agent nothing to choose between, so the generator then:

- removes each remaining wall between two cells with probability 0.1, which creates **loops** and so alternative routes;
- turns each open cell into mud with probability 0.1.

`S` is placed at the top left and `E` at the bottom right. The same seed always gives the same maze.

## How it works

### The maze as an environment

The only connection between the maze and the agent is `Maze::step(position, action)`, which returns the next position, the reward, and whether the episode is over:

| Event | Reward |
|---|---|
| Move onto an open cell | −1 |
| Move onto mud | −3 |
| Bump into a wall or the edge (the agent stays where it is) | −5 |
| Reach the exit | 0 (the episode ends) |

So the total reward of a route is minus its cost, and the best route is the one with the highest total reward.

### Q-learning

The agent keeps a table of values $Q(s, a)$: how good it is to take action $a$ in cell $s$. After every move it updates one value:

$$
Q(s,a) \leftarrow Q(s,a) + \alpha\left[r + \gamma \max_{a'} Q(s',a') - Q(s,a)\right]
$$

where $\max_{a'} Q(s',a') = 0$ when $s'$ is the exit.

| Setting | Value | Why |
|---|---|---|
| Learning rate $\alpha$ | 0.1 | Each update moves $Q$ 10% of the way towards its target |
| Discount $\gamma$ | 1 | Every episode ends, so no discounting is needed. With $\gamma = 1$ the agent minimizes the **total cost** exactly, and $Q(s,a)$ converges to minus the remaining cost to the exit |
| Initial Q-values | 0 | True values are negative, so 0 is optimistic and encourages trying unvisited moves |
| Exploration | ε-greedy, ε falling linearly from 1.0 to 0.05 | Early episodes explore at random; later episodes mostly follow what has been learned |
| Step cap | 4 × the number of open cells | Stops endless wandering. A timeout ends the episode but is **not** treated as reaching the exit: the update still uses $\max_{a'} Q(s',a')$ |

The learned values match the theory. After training on `small.txt`, the values at the start are exactly:

| $Q(S, a)$ | Value | Meaning |
|---|---|---|
| Right | −7 | The optimal route costs 7 |
| Down | −9 | One step down, one step back up, then 7 |
| Up | −12 | Bump the wall (−5), then 7 |

### Experience replay

Plain Q-learning uses each move for one update and then forgets it. With **experience replay**:

1. Every move is stored as a `Transition` $(s, a, r, s', \text{done})$ in a `RingBuffer` that holds the 1000 most recent moves. When the buffer is full, the oldest move is overwritten.
2. After each real move, the agent also re-applies the learning rule to 8 randomly chosen stored moves.

Reusing old moves is valid for two reasons:

- The maze is deterministic, so an old transition is still a true fact about it.
- Q-learning is off-policy, so it can learn from moves made under an older policy.

Measured over 100 random seeds (number of seeds that found the optimal route):

| Episodes | `small.txt`, no replay | `small.txt`, with replay | `mud.txt`, no replay | `mud.txt`, with replay |
|---|---|---|---|---|
| 20 | 2 | 94 | 1 | 95 |
| 30 | 8 | **100** | 2 | **100** |
| 100 | 62 | 100 | 43 | 100 |
| 300 | 100 | 100 | 100 | 100 |

On a 51×51 generated maze with 2000 episodes, no replay reached the exit in 0 of 5 mazes; with replay, all 5 routes were optimal.

**The cost is computation.** Replay needs about 9× fewer real moves for the same reliability (about 900 instead of 7,800 on `small.txt`), but makes about the same number of Q-updates. In reinforcement learning, real experience is usually the expensive part, so this trade-off (*sample efficiency*) is the point.

The random sampling matters too. Replaying the newest move 8 times instead of 8 random moves found the optimal `mud.txt` route for only 22 of 100 seeds after 15 episodes, compared with 77 for random sampling.

### Output

- **Route:** start at `S` and repeatedly take the action with the highest Q-value. If this does not reach `E` within the step cap (the policy loops or keeps bumping a wall), `NotConvergedError` is thrown.
- **Policy map:** the best action in every open cell (`^ v < >`). Where two moves lead to routes of exactly the same cost, either arrow is optimal. For example, from row 3, column 1 of `small.txt`, going up and going down the long way both cost 9. Cells the agent never stood on are shown as `?`.
- **Learning curve:** `output/learning_curve.csv` has one row per episode, with columns `episode,steps,total_reward,epsilon`. On `small.txt` the average episode length falls from about 65 steps in the first 100 episodes to about 8.4 in the last 100 (the optimum is 8). With replay, the greedy route is already optimal after about 30 episodes. The long early episodes mostly reflect ε: early on, the agent acts almost at random on purpose.

## Design

| File | Contents | Course topics |
|---|---|---|
| `include/Pos.h` | `Pos` with `==` and `!=`, `PosHash`, `Action`, `StepResult` | Structs, operator overloading, function objects, `enum class` |
| `include/Exceptions.h` | `MazeFileError`, `MazeFormatError`, `NotConvergedError` | Exceptions (derived from `std::runtime_error`) |
| `include/Cell.h` | Abstract base class `Cell` with virtual `reward()`, `passable()`, `symbol()`; derived `Wall`, `Open`, `Mud`, `Goal`; factory `makeCell` | Inheritance, polymorphism, `unique_ptr` |
| `include/Maze.h`, `src/Maze.cpp` | Loads and validates a maze file, stores it as a grid of `Cell` objects, implements `step()` | File streams, vectors, exceptions, pointers |
| `include/HashTable.h` | Hand-written `HashTable<K, V, Hash>` with separate chaining; doubles its buckets when the load factor exceeds 0.75 | Templates, hash tables, linked lists, pointers, rule of three |
| `include/RingBuffer.h` | Hand-written `RingBuffer<T>`: a fixed-capacity circular queue that overwrites its oldest item when full | Queues, templates |
| `include/Agent.h`, `src/Agent.cpp` | Q-learning agent with experience replay. Its Q-table is `HashTable<Pos, std::array<double, 4>, PosHash>` and its replay memory is `RingBuffer<Transition>` | Classes, structs, `<random>` |
| `include/MazeGenerator.h`, `src/MazeGenerator.cpp` | Random mazes: recursive backtracker, then extra loops and mud; `saveMaze` writes a maze file | Recursion, stacks (the call stack does the backtracking), file streams |
| `src/main.cpp` | Command line (file or `--generate`), route and policy display, CSV output | File streams, exception handling |

**Memory management.**

- The maze's cells are owned by `std::unique_ptr`, so `Maze` needs no destructor and cannot be copied by accident (rule of zero).
- `HashTable` owns raw `new`-allocated nodes. Its destructor deletes every node, and copying is disabled (`= delete`), because a copy would share nodes and both tables would delete them (rule of three).
- Resizing relinks the existing nodes rather than copying them, so references returned by `operator[]` stay valid.

## Testing

Each test is its own program. Build and run from the project root:

| Test | Build command | What it checks |
|---|---|---|
| `test_pos.cpp` | `g++ -std=c++17 -Wall -Wextra -g -Iinclude tests/test_pos.cpp -o pos_test` | `==` and `!=` on `Pos` (prints `true`/`false`) |
| `test_exceptions.cpp` | `g++ -std=c++17 -Wall -Wextra -g -Iinclude tests/test_exceptions.cpp -o exceptions_test` | Exceptions carry their message and are caught by the right handler |
| `test_cell.cpp` | `g++ -std=c++17 -Wall -Wextra -g -Iinclude tests/test_cell.cpp -o cell_test` | Every cell type's reward, passability and symbol, through base-class pointers |
| `test_hashtable.cpp` | `g++ -std=c++17 -Wall -Wextra -g -Iinclude tests/test_hashtable.cpp -o hashtable_test` | Insert, find, overwrite, forced collisions, resizing at exactly 0.75, references surviving a resize, `Pos` keys |
| `test_maze.cpp` | `g++ -std=c++17 -Wall -Wextra -g -Iinclude src/Maze.cpp tests/test_maze.cpp -o maze_test` | Loading, printing, and every invalid maze throwing the right exception |
| `test_step.cpp` | `g++ -std=c++17 -Wall -Wextra -g -Iinclude src/Maze.cpp tests/test_step.cpp -o step_test` | `step()` in all four directions: walls, open cells, mud, the exit, and the edge of a maze with no border |
| `test_ringbuffer.cpp` | `g++ -std=c++17 -Wall -Wextra -g -Iinclude tests/test_ringbuffer.cpp -o ringbuffer_test` | First-in first-out order, overwriting the oldest item when full, wrap-around, `pop`, and the error cases |
| `test_agent.cpp` | `g++ -std=c++17 -Wall -Wextra -g -Iinclude src/Maze.cpp src/Agent.cpp tests/test_agent.cpp -o agent_test` | An untrained agent throws; after training, the route is optimal on both mazes, the Q-values equal minus the remaining cost, and the mud route contains no mud. With replay (the default), 30 episodes are enough, and random sampling beats replaying only the newest move |
| `test_generator.cpp` | `g++ -std=c++17 -Wall -Wextra -g -Iinclude src/Maze.cpp src/Agent.cpp src/MazeGenerator.cpp tests/test_generator.cpp -o generator_test` | Size, border, `S` and `E`; every cell reachable (BFS); without loops the maze is a tree (V cells, V − 1 connections); loops add connections; seeds are reproducible; bad sizes throw; and on 5 generated mazes the agent's route cost equals the Dijkstra optimum |

Then run, for example, `./agent_test`. Each prints `All ... passed`, or stops at the first failing `assert` with its line number.

**Optimality.**

- On `small.txt` the shortest route is 8 steps (cost 7).
- On `mud.txt` the cheapest route is 12 steps (cost 11), compared with 15 for the short route through the mud.
- These values were worked out by hand for these small mazes.
- The agent finds them reliably: with 300 or more episodes it found the optimal route for all of 100 different random seeds on both mazes, even with replay turned off.
- On generated mazes, `test_generator.cpp` checks the agent's route cost against Dijkstra's algorithm. Dijkstra appears only in the tests.

**Memory.** `leaks --atExit -- ./hashtable_test` (and the same for the ring buffer, agent and generator tests, and `./maze mazes/small.txt`) reports `0 leaks for 0 total leaked bytes`.

## Project layout

```
maze-qlearning/
├── include/    Pos.h, Exceptions.h, Cell.h, Maze.h, HashTable.h, RingBuffer.h, Agent.h, MazeGenerator.h
├── src/        main.cpp, Maze.cpp, Agent.cpp, MazeGenerator.cpp
├── tests/      one test program per component
├── mazes/      example and invalid maze files
└── output/     learning_curve.csv, generated_maze.txt (generated, not committed)
```

## Not implemented yet

These parts of the original plan are not implemented:

- Saving and loading a trained Q-table
- Prioritized sweeping with a max-heap
