#ifndef IMAGE_H
#define IMAGE_H
#include "matrix.h"
#define TWOPI 6.2831853

#define MIN(a,b) (((a)<(b))?(a):(b))
#define MAX(a,b) (((a)>(b))?(a):(b))

// DO NOT CHANGE THIS FILE

typedef struct{
    int w,h,c;
    float *data;
} image;

// A 2d point.
// float x, y: the coordinates of the point.
typedef struct{
    float x, y;
} point;

// A descriptor for a point in an image.
// point p: x,y coordinates of the image pixel.
// int n: the number of floating point values in the descriptor.
// float *data: the descriptor for the pixel.
typedef struct{
    point p;
    int n;
    float *data;
} descriptor;

// A match between two points in an image.
// point p, q: x,y coordinates of the two matching pixels.
// int ai, bi: indexes in the descriptor array. For eliminating duplicates.
// float distance: the distance between the descriptors for the points.
typedef struct{
    point p, q;
    int ai, bi;
    float distance;
} match;

// Basic operations
float get_pixel(image im, int x, int y, int c);
void set_pixel(image im, int x, int y, int c, float v);
image copy_image(image im);
image rgb_to_grayscale(image im);
image grayscale_to_rgb(image im, float r, float g, float b);
void rgb_to_hsv(image im);
void hsv_to_rgb(image im);
void shift_image(image im, int c, float v);
void scale_image(image im, int c, float v);
void clamp_image(image im);
image get_channel(image im, int c);
int same_image(image a, image b);
image sub_image(image a, image b);
image add_image(image a, image b);
float three_way_max(float a, float b, float c);
float three_way_min(float a, float b, float c);
void print_image(image im);

// Loading and saving
image make_empty_image(int w, int h, int c);
image make_image(int w, int h, int c);
image load_image(char *filename);
image load_image_stb(char *filename, int channels);
void save_image_stb(image im, const char *name);
void save_image(image im, const char *name);
void save_png(image im, const char *name);
void free_image(image im);

// Resizing
float nn_interpolate(image im, float x, float y, int c);
image nn_resize(image im, int w, int h);
float bilinear_interpolate(image im, float x, float y, int c);
image bilinear_resize(image im, int w, int h);

// Filtering
image convolve_image(image im, image filter, int preserve);
image make_box_filter(int w);
image make_highpass_filter();
image make_sharpen_filter();
image make_emboss_filter();
image make_gaussian_filter(float sigma);
image make_gx_filter();
image make_gy_filter();
void feature_normalize(image im);
void l1_normalize(image im);
void threshold_image(image im, float thresh);
image *sobel_image(image im);
image colorize_sobel(image im);
image smooth_image(image im, float sigma);

// *******Harris and Stitching*******
image structure_matrix(image im, float sigma);
image cornerness_response(image S);
image nms_image(image im, int w);
void free_descriptors(descriptor *d, int n);
descriptor describe_index(image im, int i);
image cylindrical_project(image im, float f);
void mark_spot(image im, point p);
void mark_corners(image im, descriptor *d, int n);
image make_1d_gaussian(float sigma);
int match_compare(const void *a, const void *b);
point make_point(float x, float y);
point project_point(matrix H, point p);
image both_images(image a, image b);
image draw_matches(image a, image b, match *matches, int n, int inliers);
image draw_inliers(image a, image b, matrix H, match *m, int n, float thresh);
image find_and_draw_matches(image a, image b, float sigma, float thresh, int nms);
void detect_and_draw_corners(image im, float sigma, float thresh, int nms);
int model_inliers(matrix H, match *m, int n, float thresh);
void randomize_matches(match *m, int n);
matrix compute_homography(match *matches, int n);
image combine_images(image a, image b, matrix H);
float l1_distance(float *a, float *b, int n);
match *match_descriptors(descriptor *a, int an, descriptor *b, int bn, int *mn);
descriptor *harris_corner_detector(image im, float sigma, float thresh, int nms, int *n);
matrix RANSAC(match *m, int n, float thresh, int k, int cutoff);
image panorama_image(image a, image b, float sigma, float thresh, int nms, float inlier_thresh, int iters, int cutoff);

#endif