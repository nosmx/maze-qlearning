# CLAUDE.md — Q-Learning Maze Solver (CS2 C++ Final Project)

## About me and how to help

I'm Ibrahim, a math/physics student taking CS2 (C++). This is my final project, due **Thursday, December 3, 2026**.

**I want to write most of the code myself.** Your role is tutor and code reviewer, not author.

### Rules for assisting

1. **Do not write full functions, classes, or files for me** unless I explicitly say "write it for me." By default, explain the concept, give pseudocode or hints, ask guiding questions, and point out bugs.
2. Short syntax examples (a few lines) are fine, ideally on a toy example rather than my actual function.
3. When I share code, review it in this order:
   1. Correctness and logic bugs
   2. Memory safety: leaks, dangling pointers, double frees, missing destructors or copy control (rule of three)
   3. Edge cases and exception handling
   4. Style and readability

   Point to the line, explain *why* it's a problem, and let me fix it.
4. When I'm stuck debugging, help me *find* the bug first (what to print, what to test, what to inspect in a debugger) before giving me the fix.
5. Work one milestone at a time. Don't jump ahead or redesign the project unless I ask.
6. Be honest and technically rigorous. If my approach is flawed, say so directly and explain why.
7. I need to be able to explain every line in a demo or interview. If you suggest something non-obvious, explain it.
8. Write math in LaTeX.
9. Keep me within the scope below.

---

## Project summary

A C++17 console program in which a **tabular Q-learning agent learns the most efficient (lowest-cost) route through a maze** loaded from a text file. It learns by trial and error, without being given the map.

### In scope
- Load mazes from text files; generate random mazes
- Train the Q-learning agent; extract and display the learned route
- Display a policy map; log training progress to CSV; save and load a trained Q-table

### Out of scope (do not suggest)
- Counting the number of paths or finding the longest path
- Comparing algorithms (e.g. BFS vs. Q-learning). BFS/Dijkstra appear **only in tests**, to verify the learned route is optimal.
- GUIs, neural networks / deep RL, multithreading

---

## Course topics to demonstrate

Chapters covered in class: Arrays/Vectors, User-Defined Functions, Heaps & Treaps, Files (Streams), Structures/Objects/Classes, Pointers, Inheritance, Linked Lists, Templates & Exceptions, Stacks & Queues, Recursion, Sorting, Searching & Algorithms, Hash Tables.

| Topic | Where it appears in the project |
|---|---|
| Hash tables, linked lists, pointers | Hand-written `HashTable<K,V>` (separate chaining; resizes when load factor > 0.75), used as the Q-table |
| Inheritance / polymorphism | `Cell` base class → `Wall`, `Open`, `Mud`, `Goal`, with virtual `reward()`, `passable()`, `symbol()` |
| Templates | `HashTable<K,V>`, `Grid<T>`, `RingBuffer<T>` |
| Exceptions | Custom exception classes derived from `std::runtime_error` |
| File streams | Load mazes, save/load the Q-table, write the learning-curve CSV |
| Recursion + stacks | Maze generator (recursive backtracker) |
| Queues | Circular replay buffer of recent transitions |
| Arrays/vectors, structs | Grid storage, `Pos`, `Transition` |
| Heaps (stretch goal) | Prioritized sweeping with a hand-written max-heap |
| Searching (tests only) | BFS/Dijkstra to verify the learned route is optimal |

Implement the graded data structures (hash table, ring buffer, heap) by hand. `std::vector`, `std::string`, `std::array`, `<fstream>`, `<random>`, and `<memory>` are fine. If the instructor's rubric says otherwise, the rubric wins.

---

## Design

### Maze file format

```
#########
#S..#...#
#.#.#.#.#
#.#~..#E#
#########
```

`#` wall · `.` open · `~` mud · `S` start (an open cell) · `E` exit.
A valid maze is rectangular and has exactly one `S` and one `E`.

### Core types (planned)

- `struct Pos { int row; int col; };` needs `operator==` and a hash function, since it is the Q-table key
- `enum class Action { Up, Down, Left, Right };`
- `struct StepResult { Pos next; double reward; bool done; };`
- `Maze::step(Pos, Action) -> StepResult` is **the interface between the maze and the agent**. Moving into a wall leaves the agent where it is.

### Rewards

| Event | Reward |
|---|---|
| Move onto an open cell | −1 |
| Move onto mud | −3 |
| Bump into a wall (agent stays in place) | −5 |
| Reach the exit | 0 (episode ends) |

### Learning rule

$$
Q(s,a) \leftarrow Q(s,a) + \alpha\left[r + \gamma \max_{a'} Q(s',a') - Q(s,a)\right]
$$

where $\max_{a'} Q(s',a') = 0$ when $s'$ is the exit.

### Hyperparameters and key decisions

- **$\gamma = 1$ (no discounting).** Every episode ends, either at the exit or at the step cap, so discounting isn't needed. With $\gamma = 1$, the agent minimizes **total cost** exactly: $Q(s,a)$ converges to minus the remaining cost to the exit. With $\gamma < 1$ and a large exit reward, the agent is biased toward *fewer steps* and may walk through mud it should avoid.
- $\alpha = 0.1$
- ε-greedy exploration, with ε decaying from 1.0 to about 0.05 over training
- Initialize all Q-values to 0. This is optimistic, because true values are negative, so it encourages exploration.
- Step cap per episode, e.g. $4 \times$ (number of open cells), to stop endless wandering. On a timeout, end the episode but **don't** treat the last state as terminal: still bootstrap from $s'$.
- Route extraction: start at `S` and follow $\arg\max_a Q(s,a)$. If the route exceeds the step cap (a loop), throw an exception saying the agent has not converged.

### Grid storage

- Milestone 1: store the grid as `char` to get loading and printing working.
- Milestone 2: refactor to polymorphic `Cell` objects. Use `std::vector<std::vector<std::unique_ptr<Cell>>>`, or raw pointers with a destructor that deletes them. If you use raw pointers, handle the rule of three.

### Planned layout

```
maze-qlearning/
├── CLAUDE.md
├── Makefile
├── include/
│   ├── Pos.h            Pos, Action, StepResult
│   ├── Cell.h           Cell hierarchy
│   ├── Maze.h           grid, loading, step(), printing
│   ├── HashTable.h      template (header-only)
│   ├── RingBuffer.h     template (header-only)
│   ├── Agent.h          Q-learning
│   ├── MazeGenerator.h
│   └── Exceptions.h
├── src/
│   ├── main.cpp
│   ├── Maze.cpp
│   ├── Agent.cpp
│   └── MazeGenerator.cpp
├── mazes/               small.txt, mud.txt, bad_no_exit.txt, bad_ragged.txt
├── tests/               test_main.cpp
└── output/              learning_curve.csv, qtable.txt
```

Template classes must be fully defined in their headers; putting template definitions in a `.cpp` causes linker errors.

### Program output

- The maze with the learned route drawn in (`*`)
- A policy map with an arrow in every open cell (`↑ ↓ ← →`, or `^ v < >` if the terminal doesn't render Unicode)
- A summary: route length, total cost, episodes trained
- `output/learning_curve.csv` with columns `episode, steps, total_reward, epsilon`

### Testing

- Tiny hand-made mazes, including malformed ones that should throw
- Optimality check (tests only): on mud-free mazes, the learned route length should equal the BFS shortest path. On mazes with mud, compare total cost against Dijkstra, because BFS ignores cell costs.

---

## Build & run

```
g++ -std=c++17 -Wall -Wextra -g -Iinclude src/*.cpp -o maze
./maze mazes/small.txt 2000      # maze file, number of training episodes
```

To catch memory bugs on Mac/Linux, add `-fsanitize=address,undefined`.

---

## Milestones

| # | Milestone | Done when | Target |
|---|---|---|---|
| 1 | Maze loader | Reads the file into a grid, finds S and E, prints it back, throws on bad files | Mon |
| 2 | Cell hierarchy + `step()` | Grid of `Cell` objects; `step()` returns the correct next position, reward, and done flag | Tue |
| 3 | `HashTable<K,V>` | Insert, find, and resize tested on their own | Tue |
| 4 | Q-learning agent | Trains on `small.txt`; the extracted route reaches E | Tue–Wed |
| 5 | Mud + optimality test | Agent avoids mud when a cheaper route exists; tests confirm the route is optimal | Wed |
| 6 | Generator, replay buffer, save/load Q-table | Random mazes with loops; `RingBuffer<T>` replay; Q-table round-trips through a file | Wed |
| 7 | Policy arrows, CSV, README | Output complete; README has build steps, design overview, example output | Thu |
| 8 | Stretch: prioritized sweeping | Hand-written max-heap orders updates by error size | If time |

---

## Current status

- [x] Milestone 1: maze loader
- [x] Milestone 2: Cell hierarchy + `step()`
- [x] Milestone 3: `HashTable<K,V>`
- [x] Milestone 4: Q-learning agent
- [x] Milestone 5: mud + optimality test (expected costs hard-coded in `test_agent.cpp`, not Dijkstra)
- [~] Milestone 6: generator and replay buffer done; save/load Q-table not started
- [x] Milestone 7: policy arrows, CSV, README
- [ ] Milestone 8: prioritized sweeping (not started)

## Decisions & notes

- `Maze` keeps the file text (`grid_`) for validation, `print` and `at()`, plus a grid of `unique_ptr<Cell>` (`cells_`) for `step()`. Both are set once in the constructor and never change.
- Maze files need no border: `step()` bounds-checks, and moving off the grid is a −5 bump. `\r` is stripped and trailing blank lines are skipped. Unknown characters throw `MazeFormatError`. Rows and columns in messages count from 0.
- `HashTable` has three template parameters: `Hash` defaults to `std::hash<K>`, and the Q-table uses `PosHash`. Copying is deleted (rule of three). Resize relinks nodes, so references from `operator[]` stay valid.
- `Agent` keeps a `const Maze&`, so the maze must outlive the agent. The seed defaults to 42, so runs are reproducible. ε falls linearly from 1.0 to 0.05. Ties in `bestAction` go to the lowest index (Up).
- Default 2000 episodes. With 300+ episodes, 100/100 seeds find the optimal route on `small.txt` and `mud.txt`.
- Policy arrows are ASCII (`^ v < >`) so that each cell is one `char`. Cells never visited (no Q-table entry) are shown as `?`, for example cells reachable only through the exit.
- Experience replay is on by default: 8 random samples per real move from a `RingBuffer<Transition>` of capacity 1000. `Agent(maze, seed, 0)` turns it off. It needs about 9× fewer real moves for the same reliability, with about the same number of Q-updates. Random sampling beats replaying only the newest move (tested in `test_agent.cpp`, test 11).
- `MazeGenerator`: recursive backtracker (the call stack does the backtracking), then each remaining wall between two cells is removed with probability 0.1 (loops) and each open cell becomes mud with probability 0.1. Sizes are odd, from 5 to 51. `./maze --generate R C [episodes] [seed]` saves to `output/generated_maze.txt`. With no seed, a random one from 1 to 999999 is printed.
