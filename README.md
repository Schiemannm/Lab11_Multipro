# Lab11_Multipro

### Author
- Matthew Schiemann
### Date
- 11/19/2026
### CPE2600 121

## Overview
- The purpose of `mandelmovie` is to generate 50 frames of a zoom into the Mandelbrot set by using multiple processes. For each frame, the parent forks a child process, which uses `execl()` to run the `./mandel` program with that frame's scale, its limit, and the output file name (`mandel%d`). The scale shrinks by a constant ratio each frame so the zoom looks smooth and not choppy.

- The number of child processes running at once is set with the `-p` flag. When that many children are running, the parent calls `wait()` for one to finish before starting the next frame. At the end, it waits for all remaining children before exiting. The frames are then combined into a movie with ffmpeg

#### `ffmpeg -i mandel%d.jpg mandel.mpg`
#### `ffmpeg -framerate 10 -i mandel%d.jpg -r 25 mandel.mpg`   
-  50 frames ÷ 10 = 5 seconds


## Time Complexity
### Law of diminishing returns
[![#of parallel processors v Time](./Graph.png)](./Graph.png)


## Discussion
- Using more processes makes a large difference at first. Going from 1 to 2 processes cut the runtime almost in half (1.8x faster), and 5 processes brought it to 3.6x faster. With each frame being calculated independently, and the work is almost all cpu computes, so seperate processes can run on seperate cores at the same time and don't need to share data. 
- The gains got smaller as more processes were added. Going from 10 to 20 proceesses saved only about 1 second, and the best result was about 6.2x faster than one process, not 20x. This comes from a couple reasons:
    - My laptop only has 14 cores. Once every one is busy, the rest must wait and take turns. 
    - The deeper zoom frames use more iterations than the early ones, so they take a bit longer. With many processes, the run can't finish until the slowest frames are done. 
    - There is still "admin overhead" to call each. Each needs a fork and exec. And each needs to be written.

- More processes do not always mean a proportional speedup. 

## Lab 12 - Multithreading

### Overview
I added a -t <thread> option (1-20) to both mandel and mandelmovie.
mandelmovie still uses -p to run serveral mandel processes at once, and now it passes -t to each mandel it starts. So that multiproceesing and threading can be combined. 

Inside Mandel, compute_image() splits the image into horizontal bands, and it gives one band per thread. Each thread gets a thread_args_t struct which holds the image pointer, the x/y range, the max iterations, and its row start/end because pthread can only take a single argument. Each thread runs computer_region, which is the original pixel loop, but limited to its band. The main thread then calls pthread_join on every thread.

### Runtime results
Time to generate 50 frames (800x800) on 14 core machine

| Processes \ Threads | 1 | 2 | 5 | 10 | 20 |
| --- | --- | --- | --- | --- | --- |
| **1** | 48.58 s | 34.45 s | 20.09 s | 13.46 s | 12.46 s |
| **2** | 26.11 s | 19.10 s | 13.78 s | 11.22 s | 11.74 s |
| **5** | 16.56 s | 11.88 s | 10.96 s | 10.77 s | 10.40 s |
| **10** | 10.95 s | 10.40 s | 9.42 s | 9.21 s | 9.94 s |
| **20** | 10.68 s | 10.55 s | 11.12 s | 10.74 s | 10.07 s |

### Discussion
**Which had more impact, multithreading or multiprocessing?**
Multiprocessing had the larger impact. With only using processes, the runtime dropped from 48 s to 10s with 10 processes, while only using threads, it dropped to just 12 s even with 20 threads. At the same count, the processes were always faster.

I think this is because of how the work is divided. With threads, each image is cut into fixed bands, but some bands take much longer than others. The image is not done until the slowest band finishes up. So the other threads end up waiting. With the processes, mandel movie starts a new frame as soon as any process finishes, so the cores all stay busy. Processes also "parallelize" it by how they write each jpeg and starting the program, while threads only speed up the actual pixel calc. 

**Was there a "sweet spot"?**
Yes. The fastest runtime wsa 10 processes x 10 threads, and that was at about 9.21 s, about 5.3x faster than 1x1. Once processes x threads was about equal to or more than the 14 cores, the combinations landed around 9-10 seconds or so, and adding more made it slightly slower because of overhead. 