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
#v#>>v#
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

### Output

- **Route:** start at `S` and repeatedly take the action with the highest Q-value. If this does not reach `E` within the step cap (the policy loops or keeps bumping a wall), `NotConvergedError` is thrown.
- **Policy map:** the best action in every open cell (`^ v < >`). Where two moves lead to routes of exactly the same cost, either arrow is optimal. For example, from row 3, column 1 of `small.txt`, going up and going down the long way both cost 9.
- **Learning curve:** `output/learning_curve.csv` has one row per episode, with columns `episode,steps,total_reward,epsilon`. On `small.txt` the average episode length falls from about 65 steps in the first 100 episodes to about 9 in the last 100 (the optimum is 8; the last episodes still explore 5–14% of the time).

## Design

| File | Contents | Course topics |
|---|---|---|
| `include/Pos.h` | `Pos` with `==` and `!=`, `PosHash`, `Action`, `StepResult` | Structs, operator overloading, function objects, `enum class` |
| `include/Exceptions.h` | `MazeFileError`, `MazeFormatError`, `NotConvergedError` | Exceptions (derived from `std::runtime_error`) |
| `include/Cell.h` | Abstract base class `Cell` with virtual `reward()`, `passable()`, `symbol()`; derived `Wall`, `Open`, `Mud`, `Goal`; factory `makeCell` | Inheritance, polymorphism, `unique_ptr` |
| `include/Maze.h`, `src/Maze.cpp` | Loads and validates a maze file, stores it as a grid of `Cell` objects, implements `step()` | File streams, vectors, exceptions, pointers |
| `include/HashTable.h` | Hand-written `HashTable<K, V, Hash>` with separate chaining; doubles its buckets when the load factor exceeds 0.75 | Templates, hash tables, linked lists, pointers, rule of three |
| `include/Agent.h`, `src/Agent.cpp` | Q-learning agent; its Q-table is `HashTable<Pos, std::array<double, 4>, PosHash>` | Classes, `<random>` |
| `src/main.cpp` | Command line, route and policy display, CSV output | File streams, exception handling |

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
| `test_agent.cpp` | `g++ -std=c++17 -Wall -Wextra -g -Iinclude src/Maze.cpp src/Agent.cpp tests/test_agent.cpp -o agent_test` | An untrained agent throws; after training, the route is optimal on both mazes, the Q-values equal minus the remaining cost, and the mud route contains no mud |

Then run, for example, `./agent_test`. Each prints `All ... passed`, or stops at the first failing `assert` with its line number.

**Optimality.**

- On `small.txt` the shortest route is 8 steps (cost 7).
- On `mud.txt` the cheapest route is 12 steps (cost 11), compared with 15 for the short route through the mud.
- These values were worked out by hand for these small mazes.
- The agent finds them reliably: with 300 or more episodes it found the optimal route for all of 100 different random seeds on both mazes.

**Memory.** `leaks --atExit -- ./hashtable_test` (and the same for `./maze mazes/small.txt`) reports `0 leaks for 0 total leaked bytes`.

## Project layout

```
maze-qlearning/
├── include/    Pos.h, Exceptions.h, Cell.h, Maze.h, HashTable.h, Agent.h
├── src/        main.cpp, Maze.cpp, Agent.cpp
├── tests/      one test program per component
├── mazes/      example and invalid maze files
└── output/     learning_curve.csv (generated, not committed)
```

## Not implemented yet

These parts of the original plan are not implemented:

- Random maze generation (recursive backtracker)
- A replay buffer of recent transitions (`RingBuffer<T>`)
- Saving and loading a trained Q-table
- Prioritized sweeping with a max-heap
