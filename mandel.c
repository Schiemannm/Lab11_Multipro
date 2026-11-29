///
// mandel.c
// Based on example code found here:
// https://users.cs.fiu.edu/~cpoellab/teaching/cop4610_fall22/project3.html
//
// Converted to use jpg instead of BMP and other minor changes
//
///
#include <stdlib.h>
#include <stdio.h>
#include <unistd.h>
#include <pthread.h>
#include "jpegrw.h"

#define MIN_THREADS 1
#define MAX_THREADS 20

// Everything that a thread needs to calculate its band of the image.
typedef struct {
    imgRawImage *img;   // shared image 
    double xmin, xmax;  // x range
    double ymin, ymax;  // y range 
    int max;            // max iterations per point
    int row_start;      // first row this thread calculates
    int row_end;        // one past the last row this thread calculates
} thread_args_t;


// local routines
static int iteration_to_color( int i, int max );
static int iterations_at_point( double x, double y, int max );
static void compute_image( imgRawImage *img, double xmin, double xmax,
                           double ymin, double ymax, int max, int num_threads );
static void *compute_region( void *arg );
static void show_help();
int main( int argc, char *argv[] )
{
int c;
// These are the default configuration values used
// if no command line arguments are given.
const char *outfile = "mandel.jpg";
double xcenter = 0;
double ycenter = 0;
double xscale = 4;
double yscale = 0; // calc later
int image_width = 1000;
int image_height = 1000;
int max = 1000;
int num_threads = 1; // fallback if no command line argument is given

// For each command line argument given,
// override the appropriate configuration value.
while((c = getopt(argc,argv,"x:y:s:W:H:m:o:t:h"))!=-1) {
switch(c)
{
case 'x':
xcenter = atof(optarg);
break;
case 'y':
ycenter = atof(optarg);
break;
case 's':
xscale = atof(optarg);
break;
case 'W':
image_width = atoi(optarg);
break;
case 'H':
image_height = atoi(optarg);
break;
case 'm':
max = atoi(optarg);
break;
case 'o':
outfile = optarg;
break;
case 't':
num_threads = atoi(optarg);
break;
case 'h':
show_help();
exit(1);
break;
}
}
// Threads must be between 1 and 20.
if (num_threads < MIN_THREADS || num_threads > MAX_THREADS) {
    fprintf(stderr, "mandel: number of threads must be %d..%d\n", MIN_THREADS, MAX_THREADS);
    exit(1);
}

// Calculate y scale based on x scale (settable) and image sizes in X and Y (settable)
yscale = xscale / image_width * image_height;
// Display the configuration of the image.
printf("mandel: x=%lf y=%lf xscale=%lf yscale=%1f max=%d threads=%d outfile=%s\n",
       xcenter,ycenter,xscale,yscale,max,num_threads,outfile);
// Create a raw image of the appropriate size.
imgRawImage* img = initRawImage(image_width,image_height);
// Fill it with a black
setImageCOLOR(img,0);
// Compute the Mandelbrot image
compute_image(img,xcenter-xscale/2,xcenter+xscale/2,ycenter-yscale/2,ycenter+yscale/2,max,num_threads);
// Save the image in the stated file.
storeJpegImageFile(img,outfile);
// free the mallocs
freeRawImage(img);
return 0;
}
/*
Return the number of iterations at point x, y
in the Mandelbrot space, up to a maximum of max.
*/
int iterations_at_point( double x, double y, int max )
{
double x0 = x;
double y0 = y;
int iter = 0;
while( (x*x + y*y <= 4) && iter < max ) {
double xt = x*x - y*y + x0;
double yt = 2*x*y + y0;
x = xt;
y = yt;
iter++;
}
return iter;
}
/*
Compute an entire Mandelbrot image, writing each point to the given bitmap.
Scale the image to the range (xmin-xmax,ymin-ymax), limiting iterations to "max"
*/
void compute_image(imgRawImage* img, double xmin, double xmax, double ymin, double ymax, int max, int num_threads )
{
    int height = img->height;
    pthread_t threads[MAX_THREADS];
    thread_args_t args[MAX_THREADS];

    // Don't make more threads than there are rows.
    if (num_threads > height) num_threads = height;

    // Give each thread its own band of rows and start it.
    for (int t = 0; t < num_threads; t++) {
        args[t].img = img;
        args[t].xmin = xmin;
        args[t].xmax = xmax;
        args[t].ymin = ymin;
        args[t].ymax = ymax;
        args[t].max = max;
        // Split rows evenly; leftover rows get spread across the bands.
        args[t].row_start = t * height / num_threads;
        args[t].row_end   = (t + 1) * height / num_threads;

        if (pthread_create(&threads[t], NULL, compute_region, &args[t]) != 0) {
            perror("pthread_create");
            exit(1);
        }
    }

    // Main thread waits for every band to finish before the image is saved.
    for (int t = 0; t < num_threads; t++) {
        if (pthread_join(threads[t], NULL) != 0) {
            perror("pthread_join");
            exit(1);
        }
    }
}

/*
Thread function: compute every pixel in rows row_start..row_end-1.
compute_image() loop, limited to one band.
*/
void *compute_region( void *arg )
{
    thread_args_t *a = (thread_args_t *)arg;
    int width = a->img->width;
    int height = a->img->height;

    for(int j = a->row_start; j < a->row_end; j++) {
        for(int i = 0; i < width; i++) {
            double x = a->xmin + i*(a->xmax-a->xmin)/width;
            double y = a->ymin + j*(a->ymax-a->ymin)/height;
            int iters = iterations_at_point(x,y,a->max);
            setPixelCOLOR(a->img,i,j,iteration_to_color(iters,a->max));
        }
    }
    return NULL;
}
/*
Convert a iteration number to a color.
Here, we just scale to gray with a maximum of imax.
Modify this function to make more interesting colors.
*/
int iteration_to_color( int iters, int max )
{
int color = 0xFFFFFF*iters/(double)max;
return color;
}
// Show help message
void show_help()
{
printf("Use: mandel [options]\n");
printf("Where options are:\n");
printf("-m <max> The maximum number of iterations per point. (default=1000)\n");
printf("-x <coord> X coordinate of image center point. (default=0)\n");
printf("-y <coord> Y coordinate of image center point. (default=0)\n");
printf("-s <scale> Scale of the image in Mandlebrot coordinates (X-axis). (default=4)\n");
printf("-W <pixels> Width of the image in pixels. (default=1000)\n");
printf("-H <pixels> Height of the image in pixels. (default=1000)\n");
printf("-o <file> Set output file. (default=mandel.bmp)\n");
printf("-h Show this help text.\n");
printf("\nSome examples are:\n");
printf("mandel -x -0.5 -y -0.5 -s 0.2\n");
printf("mandel -x -.38 -y -.665 -s .05 -m 100\n");
printf("mandel -x 0.286932 -y 0.014287 -s .0005 -m 1000\n\n");
}
