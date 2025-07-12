#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <math.h>
#include <assert.h>
#include "image.h"
#include "matrix.h"

#define TWOPI 6.2831853
int invalid = -999999;

// Basic operations
float get_pixel(image im, int x, int y, int c)
{
    // Handle out of bounds by clamping to nearest valid pixel
    x = x < 0 ? 0 : (x >= im.w ? im.w - 1 : x);
    y = y < 0 ? 0 : (y >= im.h ? im.h - 1 : y);
    c = c < 0 ? 0 : (c >= im.c ? im.c - 1 : c);
    
    // Calculate the index in the 1D array
    // The correct order is c * h * w + y * w + x
    return im.data[c * im.w * im.h + y * im.w + x];
}

void set_pixel(image im, int x, int y, int c, float v)
{
    // Only set pixel if within bounds
    if (x < 0 || x >= im.w || y < 0 || y >= im.h || c < 0 || c >= im.c) return;
    
    im.data[c * im.w * im.h + y * im.w + x] = v;
}

image copy_image(image im)
{
    image copy = make_image(im.w, im.h, im.c);
    memcpy(copy.data, im.data, im.w * im.h * im.c * sizeof(float));
    return copy;
}

image rgb_to_grayscale(image im)
{
    assert(im.c == 3);
    image gray = make_image(im.w, im.h, 1);
    
    // Using standard conversion weights
    float weights[] = {0.299, 0.587, 0.114};
    
    for (int y = 0; y < im.h; y++) {
        for (int x = 0; x < im.w; x++) {
            float val = 0;
            for (int c = 0; c < 3; c++) {
                val += weights[c] * get_pixel(im, x, y, c);
            }
            set_pixel(gray, x, y, 0, val);
        }
    }
    return gray;
}

// These might be handy
float three_way_max(float a, float b, float c)
{
    return (a > b) ? ( (a > c) ? a : c) : ( (b > c) ? b : c) ;
}

float three_way_min(float a, float b, float c)
{
    return (a < b) ? ( (a < c) ? a : c) : ( (b < c) ? b : c) ;
}

// TODO: Implement this function & check its correctness
image grayscale_to_rgb(image im, float r, float g, float b){
	image rgb = make_image(im.w, im.h, 3);
	for (int y = 0; y < im.h; y++) {
        for (int x = 0; x < im.w; x++) {
            float val = get_pixel(im, x, y, 0);
            set_pixel(rgb, x, y, 0, val * r);
            set_pixel(rgb, x, y, 1, val * g);
            set_pixel(rgb, x, y, 2, val * b);
        }
    }
	return rgb;
}

void rgb_to_hsv(image im)
{
    for (int y = 0; y < im.h; y++) {
        for (int x = 0; x < im.w; x++) {
            float r = get_pixel(im, x, y, 0);
            float g = get_pixel(im, x, y, 1);
            float b = get_pixel(im, x, y, 2);
            
            float V = three_way_max(r, g, b);
            float m = three_way_min(r, g, b);
            float C = V - m;
            
            float S = (V == 0) ? 0 : C/V;
            float H = 0;
            
            if (C != 0) {
                if (V == r) {
                    H = (g - b)/C;
                    if (H < 0) H += 6;
                } else if (V == g) {
                    H = ((b - r)/C) + 2;
                } else if (V == b) {
                    H = ((r - g)/C) + 4;
                }
                H = H/6.0;
            }
            
            set_pixel(im, x, y, 0, H);
            set_pixel(im, x, y, 1, S);
            set_pixel(im, x, y, 2, V);
        }
    }
}

void hsv_to_rgb(image im)
{
    for (int y = 0; y < im.h; y++) {
        for (int x = 0; x < im.w; x++) {
            float H = get_pixel(im, x, y, 0) * 6;
            float S = get_pixel(im, x, y, 1);
            float V = get_pixel(im, x, y, 2);
            
            float C = V * S;
            float X = C * (1 - fabs(fmod(H, 2) - 1));
            float m = V - C;
            
            float r, g, b;
            if (H < 1) {
                r = C; g = X; b = 0;
            } else if (H < 2) {
                r = X; g = C; b = 0;
            } else if (H < 3) {
                r = 0; g = C; b = X;
            } else if (H < 4) {
                r = 0; g = X; b = C;
            } else if (H < 5) {
                r = X; g = 0; b = C;
            } else {
                r = C; g = 0; b = X;
            }
            
            set_pixel(im, x, y, 0, r + m);
            set_pixel(im, x, y, 1, g + m);
            set_pixel(im, x, y, 2, b + m);
        }
    }
}

void shift_image(image im, int c, float v)
{
    // Add value v to all pixels in channel c
    for (int y = 0; y < im.h; y++) {
        for (int x = 0; x < im.w; x++) {
            float current = get_pixel(im, x, y, c);
            set_pixel(im, x, y, c, current + v);
        }
    }
}

void clamp_image(image im)
{
    // Clamp all pixel values to [0,1]
    for (int c = 0; c < im.c; c++) {
        for (int y = 0; y < im.h; y++) {
            for (int x = 0; x < im.w; x++) {
                float v = get_pixel(im, x, y, c);
                v = v < 0 ? 0 : (v > 1 ? 1 : v);
                set_pixel(im, x, y, c, v);
            }
        }
    }
}

// TODO: Implement this function
void scale_image(image im, int c, float v){
	for (int y = 0; y < im.h; y++) {
        for (int x = 0; x < im.w; x++) {
            float current = get_pixel(im, x, y, c);
            set_pixel(im, x, y, c, current * v);
        }
    }
}

// TODO: Implement this function
image get_channel(image im, int c){
	image channel = make_image(im.w, im.h, 1);
	for (int y = 0; y < im.h; y++) {
        for (int x = 0; x < im.w; x++) {
            float current = get_pixel(im, x, y, c);
            set_pixel(channel, x, y, 0, current);
        }
    }
	return channel;
}

// TODO: Implement this function
int same_image(image a, image b){
	if (a.w != b.w || a.h != b.h || a.c != b.c){
		return 0;
	}
	for (int i = 0; i < a.w*a.h*a.c; i++){
		if (a.data[i] != b.data[i]){
			return 0;
		}
	}
	return 1;
}

image add_image(image a, image b)
{
    assert(a.w == b.w && a.h == b.h && a.c == b.c);
    
    image output = make_image(a.w, a.h, a.c);
    for(int i = 0; i < a.w*a.h*a.c; ++i) {
        output.data[i] = a.data[i] + b.data[i];
    }
    return output;
}

image sub_image(image a, image b)
{
    assert(a.w == b.w && a.h == b.h && a.c == b.c);
    
    image output = make_image(a.w, a.h, a.c);
    for(int i = 0; i < a.w*a.h*a.c; ++i) {
        output.data[i] = a.data[i] - b.data[i];
    }
    return output;
}

// Loading and saving
image make_empty_image(int w, int h, int c)
{
    image out;
    out.data = 0;
    out.h = h;
    out.w = w;
    out.c = c;
    return out;
}

image make_image(int w, int h, int c)
{
    image out = make_empty_image(w,h,c);
    out.data = calloc(h*w*c, sizeof(float));
    return out;
}

#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"
#define STB_IMAGE_WRITE_IMPLEMENTATION
#include "stb_image_write.h"

void save_image_stb(image im, const char *name)
{
    char buff[256];
    sprintf(buff, "%s.jpg", name);
    unsigned char *data = calloc(im.w*im.h*im.c, sizeof(char));
    int i,k;
    for(k = 0; k < im.c; ++k){
        for(i = 0; i < im.w*im.h; ++i){
            data[i*im.c+k] = (unsigned char) roundf((255*im.data[i + k*im.w*im.h]));
        }
    }
    //int success = stbi_write_png(buff, im.w, im.h, im.c, data, im.w*im.c);
    int success = stbi_write_jpg(buff, im.w, im.h, im.c, data, 100);
    free(data);
    if(!success) fprintf(stderr, "Failed to write image %s\n", buff);
}

void save_image(image im, const char *name)
{
    save_image_stb(im, name);
}

image load_image_stb(char *filename, int channels)
{
    int w, h, c;
    unsigned char *data = stbi_load(filename, &w, &h, &c, channels);
    if (!data) {
        fprintf(stderr, "Cannot load image \"%s\"\nSTB Reason: %s\n",
            filename, stbi_failure_reason());
        exit(0);
    }
    if (channels) c = channels;
    int i,j,k;
    image im = make_image(w, h, c);
    for(k = 0; k < c; ++k){
        for(j = 0; j < h; ++j){
            for(i = 0; i < w; ++i){
                int dst_index = i + w*j + w*h*k;
                int src_index = k + c*i + c*w*j;
                im.data[dst_index] = (float)data[src_index]/255.;
            }
        }
    }
    //We don't like alpha channels, #YOLO
    if(im.c == 4) im.c = 3;
    free(data);
    return im;
}

image load_image(char *filename)
{
    image out = load_image_stb(filename, 0);
    return out;
}

void free_image(image im)
{
    free(im.data);
}

void save_png(image im, const char *name){
	char buff[256];
    sprintf(buff, "%s.png", name);
    unsigned char *data = calloc(im.w*im.h*im.c, sizeof(char));
    int i,k;
    for(k = 0; k < im.c; ++k){
        for(i = 0; i < im.w*im.h; ++i){
            data[i*im.c+k] = (unsigned char) roundf((255*im.data[i + k*im.w*im.h]));
        }
    }
    int success = stbi_write_png(buff, im.w, im.h, im.c, data, im.w*im.c);
    // int success = stbi_write_jpg(buff, im.w, im.h, im.c, data, 100);
    free(data);
    if(!success) fprintf(stderr, "Failed to write image %s\n", buff);
}

void print_image(image im)
{
    int i,j,k;
    for(i = 0; i < im.c; ++i){
        printf("%d\n", i);
        for(j = 0; j < im.h; ++j){
            for(k = 0; k < im.w; ++k){
                printf("%.2f, ", im.data[i*im.h*im.w + j*im.w + k]);
            }
            printf("\n");
            }
        printf("\n");
    }
}

// Resizing
float nn_interpolate(image im, float x, float y, int c)
{
    // Round to nearest integer using proper rounding, not truncation
    int ix = round(x);
    int iy = round(y);
    
    // Get pixel value at nearest coordinate
    return get_pixel(im, ix, iy, c);
}

image nn_resize(image im, int w, int h)
{
    // Create a new image with target dimensions
    image resized = make_image(w, h, im.c);
    
    // Calculate scaling factors
    float w_scale = (float)(im.w) / w;
    float h_scale = (float)(im.h) / h;
    
    // For each pixel in new image
    for(int k = 0; k < im.c; ++k) {
        for(int j = 0; j < h; ++j) {
            for(int i = 0; i < w; ++i) {
                // Map new coordinates back to original image
                float x = i * w_scale;
                float y = j * h_scale;
                
                // Set pixel using nearest neighbor interpolation
                float val = nn_interpolate(im, x, y, k);
                set_pixel(resized, i, j, k, val);
            }
        }
    }
    
    return resized;
}

float bilinear_interpolate(image im, float x, float y, int c)
{
    // Get the four surrounding integer coordinates
    int x1 = floor(x);
    int y1 = floor(y);
    int x2 = ceil(x);
    int y2 = ceil(y);
    
    // Handle the case where x or y is exactly on an integer boundary
    if (x2 == x1) x2 = x1 + 1;
    if (y2 == y1) y2 = y1 + 1;
    
    // Get the four surrounding pixel values
    float q11 = get_pixel(im, x1, y1, c);
    float q12 = get_pixel(im, x1, y2, c);
    float q21 = get_pixel(im, x2, y1, c);
    float q22 = get_pixel(im, x2, y2, c);
    
    // Calculate interpolation weights
    float x2_x = x2 - x;
    float x_x1 = x - x1;
    float y2_y = y2 - y;
    float y_y1 = y - y1;
    
    // Perform bilinear interpolation
    // The formula is:
    // f(x,y) = (1-a)(1-b)f(x1,y1) + a(1-b)f(x2,y1) + (1-a)bf(x1,y2) + abf(x2,y2)
    // where a = (x-x1)/(x2-x1) and b = (y-y1)/(y2-y1)
    float r1 = (x2_x * q11 + x_x1 * q21);
    float r2 = (x2_x * q12 + x_x1 * q22);
    float p = (y2_y * r1 + y_y1 * r2);
    
    return p;
}

image bilinear_resize(image im, int w, int h)
{
    // Create a new image with target dimensions
    image resized = make_image(w, h, im.c);
    
    // Calculate scaling factors
    float w_scale = (float)(im.w - 1) / (w - 1);
    float h_scale = (float)(im.h - 1) / (h - 1);
    
    // For each pixel in new image
    for(int k = 0; k < im.c; ++k) {
        for(int j = 0; j < h; ++j) {
            for(int i = 0; i < w; ++i) {
                // Map new coordinates back to original image
                float x = i * w_scale;
                float y = j * h_scale;
                
                // Set pixel using bilinear interpolation
                float val = bilinear_interpolate(im, x, y, k);
                set_pixel(resized, i, j, k, val);
            }
        }
    }
    
    return resized;
}

// Filtering
image convolve_image(image im, image filter, int preserve)
{
    assert(filter.c == 1 || filter.c == im.c);
    
    image output = make_image(im.w, im.h, preserve ? im.c : 1);
    
    // For each pixel in the image
    for(int y = 0; y < im.h; ++y) {
        for(int x = 0; x < im.w; ++x) {
            for(int c = 0; c < (preserve ? im.c : 1); ++c) {
                float sum = 0;
                // Apply filter
                for(int fy = 0; fy < filter.h; ++fy) {
                    for(int fx = 0; fx < filter.w; ++fx) {
                        int cx = x - filter.w/2 + fx;
                        int cy = y - filter.h/2 + fy;
                        float filter_val = filter.data[fx + fy*filter.w];
                        float pixel_val = get_pixel(im, cx, cy, c);
                        sum += filter_val * pixel_val;
                    }
                }
                set_pixel(output, x, y, c, sum);
            }
        }
    }
    return output;
}

image make_box_filter(int w)
{
    image filter = make_image(w, w, 1);
    float val = 1.0f / (w * w);
    for(int i = 0; i < w*w; ++i) {
        filter.data[i] = val;
    }
    return filter;
}

image make_highpass_filter()
{
    image filter = make_image(3, 3, 1);
    filter.data[0] = 0; filter.data[1] = -1; filter.data[2] = 0;
    filter.data[3] = -1; filter.data[4] = 4; filter.data[5] = -1;
    filter.data[6] = 0; filter.data[7] = -1; filter.data[8] = 0;
    return filter;
}

image make_sharpen_filter()
{
    image filter = make_image(3, 3, 1);
    filter.data[0] = 0; filter.data[1] = -1; filter.data[2] = 0;
    filter.data[3] = -1; filter.data[4] = 5; filter.data[5] = -1;
    filter.data[6] = 0; filter.data[7] = -1; filter.data[8] = 0;
    return filter;
}

image make_emboss_filter()
{
    image filter = make_image(3, 3, 1);
    filter.data[0] = -2; filter.data[1] = -1; filter.data[2] = 0;
    filter.data[3] = -1; filter.data[4] = 1; filter.data[5] = 1;
    filter.data[6] = 0; filter.data[7] = 1; filter.data[8] = 2;
    return filter;
}

image make_gaussian_filter(float sigma)
{
    int w = (int)ceil(6 * sigma);
    if(w % 2 == 0) w++; // Make sure width is odd
    image filter = make_image(w, w, 1);
    
    float sum = 0;
    for(int y = 0; y < w; ++y) {
        for(int x = 0; x < w; ++x) {
            float dx = x - w/2;
            float dy = y - w/2;
            float val = exp(-(dx*dx + dy*dy)/(2*sigma*sigma));
            filter.data[y*w + x] = val;
            sum += val;
        }
    }
    
    // Normalize
    for(int i = 0; i < w*w; ++i) {
        filter.data[i] /= sum;
    }
    
    return filter;
}

image make_gx_filter()
{
    image filter = make_image(3, 3, 1);
    filter.data[0] = -1; filter.data[1] = 0; filter.data[2] = 1;
    filter.data[3] = -2; filter.data[4] = 0; filter.data[5] = 2;
    filter.data[6] = -1; filter.data[7] = 0; filter.data[8] = 1;
    return filter;
}

image make_gy_filter()
{
    image filter = make_image(3, 3, 1);
    filter.data[0] = -1; filter.data[1] = -2; filter.data[2] = -1;
    filter.data[3] = 0; filter.data[4] = 0; filter.data[5] = 0;
    filter.data[6] = 1; filter.data[7] = 2; filter.data[8] = 1;
    return filter;
}

void feature_normalize(image im)
{
    float min = im.data[0];
    float max = im.data[0];
    
    // Find min and max values
    for(int i = 0; i < im.w*im.h*im.c; ++i) {
        if(im.data[i] < min) min = im.data[i];
        if(im.data[i] > max) max = im.data[i];
    }
    
    // Normalize to [0,1] range
    float range = max - min;
    if(range != 0) {
        for(int i = 0; i < im.w*im.h*im.c; ++i) {
            im.data[i] = (im.data[i] - min) / range;
        }
    }
}

void l1_normalize(image im)
{
    float sum = 0;
    // Calculate sum of absolute values
    for(int i = 0; i < im.w * im.h * im.c; ++i) {
        sum += fabs(im.data[i]);
    }
    // Normalize
    if(sum > 0) {
        for(int i = 0; i < im.w * im.h * im.c; ++i) {
            im.data[i] /= sum;
        }
    }
}

// TODO: Implement this function & check its correctness
void threshold_image(image im, float thresh){
	for (int i = 0; i < im.w * im.h * im.c; i++){
		if (im.data[i] > thresh){
			im.data[i] = 1;
		}
		else{
			im.data[i] = 0;
		}
	}
}

image *sobel_image(image im)
{
    image *sobel = calloc(2, sizeof(image));
    image gx = make_gx_filter();
    image gy = make_gy_filter();
    
    // Get x and y gradients
    image gx_im = convolve_image(im, gx, 0);
    image gy_im = convolve_image(im, gy, 0);
    
    // Calculate magnitude and direction
    sobel[0] = make_image(im.w, im.h, 1);  // magnitude
    sobel[1] = make_image(im.w, im.h, 1);  // direction
    
    for(int y = 0; y < im.h; ++y) {
        for(int x = 0; x < im.w; ++x) {
            float dx = get_pixel(gx_im, x, y, 0);
            float dy = get_pixel(gy_im, x, y, 0);
            float magnitude = sqrt(dx*dx + dy*dy);
            float direction = atan2(dy, dx);
            set_pixel(sobel[0], x, y, 0, magnitude);
            set_pixel(sobel[1], x, y, 0, direction);
        }
    }
    
    free_image(gx);
    free_image(gy);
    free_image(gx_im);
    free_image(gy_im);
    
    return sobel;
}

image colorize_sobel(image im)
{
    image *sobel = sobel_image(im);
    image colorized = make_image(im.w, im.h, 3);
    
    // Use magnitude for value/saturation and direction for hue
    for(int y = 0; y < im.h; ++y) {
        for(int x = 0; x < im.w; ++x) {
            float magnitude = get_pixel(sobel[0], x, y, 0);
            float direction = get_pixel(sobel[1], x, y, 0);
            
            // Convert direction to hue (normalize from [-pi,pi] to [0,1])
            float hue = (direction + TWOPI/2) / TWOPI;
            if(hue < 0) hue += 1;
            if(hue > 1) hue -= 1;
            
            // Set HSV values (stored as RGB temporarily)
            set_pixel(colorized, x, y, 0, hue);          // Hue
            set_pixel(colorized, x, y, 1, magnitude);    // Saturation
            set_pixel(colorized, x, y, 2, magnitude);    // Value
        }
    }
    
    // Convert HSV to RGB
    rgb_to_hsv(colorized);
    hsv_to_rgb(colorized);
    
    free_image(sobel[0]);
    free_image(sobel[1]);
    free(sobel);
    
    return colorized;
}

// Smooths an image using separable Gaussian filter.
// image im: image to smooth.
// float sigma: std dev. for Gaussian.
// returns: smoothed image.
image smooth_image(image im, float sigma)
{
    if(0){
        image g = make_gaussian_filter(sigma);
        image s = convolve_image(im, g, 1);
        free_image(g);
        return s;
    } else {
        // TODO: optional, use two convolutions with 1d gaussian filter.
        // If you implement, disable the above if check.
        image f1d = make_1d_gaussian(sigma);
        image horizsmoth = convolve_image(im, f1d, 1);
        f1d.w = f1d.h;
        f1d.h= 1;
        image s = convolve_image(horizsmoth, f1d, 1);
        free_image(f1d);
        free_image(horizsmoth);
        return s;
    }
}

// *******Harris and Stitching*******
// Calculate the structure matrix of an image.
// image im: the input image.
// float sigma: std dev. to use for weighted sum.
// returns: structure matrix. 1st channel is Ix^2, 2nd channel is Iy^2,
//          third channel is IxIy.
image structure_matrix(image im, float sigma)
{
    image S = make_image(im.w, im.h, 3);
    
    // Get x and y gradients
    image gx = make_gx_filter();
    image gy = make_gy_filter();
    
    image Ix = convolve_image(im, gx, 0);
    image Iy = convolve_image(im, gy, 0);
    
    // Calculate Ix^2, Iy^2, and IxIy
    for(int y = 0; y < im.h; ++y) {
        for(int x = 0; x < im.w; ++x) {
            float ix = get_pixel(Ix, x, y, 0);
            float iy = get_pixel(Iy, x, y, 0);
            
            set_pixel(S, x, y, 0, ix*ix); // Ix^2
            set_pixel(S, x, y, 1, iy*iy); // Iy^2
            set_pixel(S, x, y, 2, ix*iy); // IxIy
        }
    }
    
    // Apply Gaussian smoothing to each channel
    image S_smooth = smooth_image(S, sigma);
    
    free_image(gx);
    free_image(gy);
    free_image(Ix);
    free_image(Iy);
    free_image(S);
    
    return S_smooth;
}

// Estimate the cornerness of each pixel given a structure matrix S.
// image S: structure matrix for an image.
// returns: a response map of cornerness calculations.
image cornerness_response(image S)
{
	// We'll use formulation det(S) - alpha * trace(S)^2, alpha = .06.
    image R = make_image(S.w, S.h, 1);
    const float alpha = 0.06; // Given alpha value
    
    // For each pixel
    for(int y = 0; y < S.h; ++y) {
        for(int x = 0; x < S.w; ++x) {
            // Get the structure tensor components
            float Ix2 = get_pixel(S, x, y, 0);    // First channel: Ix^2
            float Iy2 = get_pixel(S, x, y, 1);    // Second channel: Iy^2
            float IxIy = get_pixel(S, x, y, 2);   // Third channel: IxIy
            
            // Calculate determinant: det(S) = Ix2*Iy2 - IxIy^2
            float det = Ix2*Iy2 - IxIy*IxIy;
            
            // Calculate trace: trace(S) = Ix2 + Iy2
            float trace = Ix2 + Iy2;
            
            // Calculate response: R = det(S) - alpha * trace(S)^2
            float response = det - alpha * trace * trace;
            
            // Store the response
            set_pixel(R, x, y, 0, response);
        }
    }
    return R;
}

// Perform non-max supression on an image of feature responses.
// image im: 1-channel image of feature responses.
// int w: distance to look for larger responses.
// returns: image with only local-maxima responses within w pixels.
image nms_image(image im, int w)
{
    image r = copy_image(im);
    
    // For every pixel in the image
    for(int y = 0; y < im.h; ++y) {
        for(int x = 0; x < im.w; ++x) {
            float current = get_pixel(im, x, y, 0);
            
            // For neighbors within w (using Chebyshev distance)
            for(int dy = -w; dy <= w; ++dy) {
                for(int dx = -w; dx <= w; ++dx) {
                    // Skip the center pixel itself
                    if(dx == 0 && dy == 0) continue;
                    
                    // Get neighbor value
                    float neighbor = get_pixel(im, x + dx, y + dy, 0);
                    
                    // If any neighbor has higher response, suppress this pixel
                    if(neighbor > current) {
                        set_pixel(r, x, y, 0, invalid);
                        goto next_pixel; // Break both loops once we find a higher neighbor
                    }
                }
            }
            next_pixel:;
        }
    }
    return r;
}

void free_descriptors(descriptor *d, int n)
{
    int i;
    for(i = 0; i < n; ++i){
        free(d[i].data);
    }
    free(d);
}

// Create a feature descriptor for an index in an image.
// image im: source image.
// int i: index in image for the pixel we want to describe.
// returns: descriptor for that index.
descriptor describe_index(image im, int i)
{
    int w = 5;
    descriptor d;
    d.p.x = i%im.w;
    d.p.y = i/im.w;
    d.data = calloc(w*w*im.c, sizeof(float));
    d.n = w*w*im.c;
    int c, dx, dy;
    int count = 0;
    // If you want you can experiment with other descriptors
    // This subtracts the central value from neighbors
    // to compensate some for exposure/lighting changes.
    for(c = 0; c < im.c; ++c){
        float cval = im.data[c*im.w*im.h + i];
        for(dx = -w/2; dx < (w+1)/2; ++dx){
            for(dy = -w/2; dy < (w+1)/2; ++dy){
                float val = get_pixel(im, i%im.w+dx, i/im.w+dy, c);
                d.data[count++] = cval - val;
            }
        }
    }
    return d;
}

// Project an image onto a cylinder.
// image im: image to project.
// float f: focal length used to take image (in pixels).
// returns: image projected onto cylinder, then flattened.
image cylindrical_project(image im, float f)
{
    //TODO: project image onto a cylinder
    int xc = im.w / 2;
    int yc = im.h / 2;
    float val, x, y, s;
    float xo, yo;
    float angtotal = 2 * atanf(xc / f);
    s = f;
    /*s = im.w / angtotal;*/
    int w = roundf(angtotal *s);
    int xcd = w / 2;
    /*for (int i = 0; i < c.w; i++){*/
      /*for (int j = 0; j < c.h; j++){*/
        /*for (int k=0; k<c.c; k++){*/
          /*set_pixel(c, i, j, k, 0.0);*/
        /*}*/
      /*}*/
    /*}*/
    image c = make_image(w, im.h, im.c);
    for (int i = 0; i < w; i++){
      for (int j = 0; j < c.h; j++){
        x = i - xcd;
        y = j - yc;
        xo = f * tanf(x / s);
        yo = y * sqrtf(xo * xo + f * f) / s + yc;
        xo += xc;
        /*if(xo>-1 && xo < c.w && yo >-1 && yo<c.h){*/
          for (int k=0; k<c.c; k++){
            val = nn_interpolate(im, xo, yo, k);
            set_pixel(c, i, j, k, val);
        /*}*/
        }
      }
    }
    return c;
}

// Marks the spot of a point in an image.
// image im: image to mark.
// ponit p: spot to mark in the image.
void mark_spot(image im, point p)
{
    int x = p.x;
    int y = p.y;
    int i;
    for(i = -9; i < 10; ++i){
        set_pixel(im, x+i, y, 0, 1);
        set_pixel(im, x, y+i, 0, 1);
        set_pixel(im, x+i, y, 1, 0);
        set_pixel(im, x, y+i, 1, 0);
        set_pixel(im, x+i, y, 2, 1);
        set_pixel(im, x, y+i, 2, 1);
    }
}

// Marks corners denoted by an array of descriptors.
// image im: image to mark.
// descriptor *d: corners in the image.
// int n: number of descriptors to mark.
void mark_corners(image im, descriptor *d, int n)
{
    int i;
    for(i = 0; i < n; ++i){
        mark_spot(im, d[i].p);
    }
}

// Creates a 1d Gaussian filter.
// float sigma: standard deviation of Gaussian.
// returns: single row image of the filter.
// TODO: Check this functions implementation 
image make_1d_gaussian(float sigma)
{
    // Calculate filter width based on sigma (cover ~6 standard deviations)
    int w = (int)ceil(6 * sigma);
    if(w % 2 == 0) w++; // Ensure width is odd for symmetric filter
    
    // Create 1D filter
    image filter = make_image(w, 1, 1);
    
    float sum = 0;
    int center = w/2;
    
    // Fill in Gaussian values
    for(int x = 0; x < w; ++x) {
        float dx = x - center;
        float val = exp(-(dx*dx)/(2*sigma*sigma));
        filter.data[x] = val;
        sum += val;
    }
    
    // Normalize the filter
    for(int x = 0; x < w; ++x) {
        filter.data[x] /= sum;
    }
    
    return filter;
}

// Comparator for matches
// const void *a, *b: pointers to the matches to compare.
// returns: result of comparison, 0 if same, 1 if a > b, -1 if a < b.
int match_compare(const void *a, const void *b)
{
    match *ra = (match *)a;
    match *rb = (match *)b;
    if (ra->distance < rb->distance) return -1;
    else if (ra->distance > rb->distance) return  1;
    else return 0;
}

// Helper function to create 2d points.
// float x, y: coordinates of point.
// returns: the point.
point make_point(float x, float y)
{
    point p;
    p.x = x; p.y = y;
    return p;
}

// Place two images side by side on canvas, for drawing matching pixels.
// image a, b: images to place.
// returns: image with both a and b side-by-side.
image both_images(image a, image b)
{
    image both = make_image(a.w + b.w, a.h > b.h ? a.h : b.h, a.c > b.c ? a.c : b.c);
    int i,j,k;
    for(k = 0; k < a.c; ++k){
        for(j = 0; j < a.h; ++j){
            for(i = 0; i < a.w; ++i){
                set_pixel(both, i, j, k, get_pixel(a, i, j, k));
            }
        }
    }
    for(k = 0; k < b.c; ++k){
        for(j = 0; j < b.h; ++j){
            for(i = 0; i < b.w; ++i){
                set_pixel(both, i+a.w, j, k, get_pixel(b, i, j, k));
            }
        }
    }
    return both;
}

// Draws lines between matching pixels in two images.
// image a, b: two images that have matches.
// match *matches: array of matches between a and b.
// int n: number of matches.
// int inliers: number of inliers at beginning of matches, drawn in green.
// returns: image with matches drawn between a and b on same canvas.
image draw_matches(image a, image b, match *matches, int n, int inliers)
{
    image both = both_images(a, b);
    int i,j;
    for(i = 0; i < n; ++i){
        int bx = matches[i].p.x; 
        int ex = matches[i].q.x; 
        int by = matches[i].p.y;
        int ey = matches[i].q.y;
        for(j = bx; j < ex + a.w; ++j){
            int r = (float)(j-bx)/(ex+a.w - bx)*(ey - by) + by;
            set_pixel(both, j, r, 0, i<inliers?0:1);
            set_pixel(both, j, r, 1, i<inliers?1:0);
            set_pixel(both, j, r, 2, 0);
        }
    }
    return both;
}

// Draw the matches with inliers in green between two images.
// image a, b: two images to match.
// matches *
image draw_inliers(image a, image b, matrix H, match *m, int n, float thresh)
{
    int inliers = model_inliers(H, m, n, thresh);
    image lines = draw_matches(a, b, m, n, inliers);
    return lines;
}

// Find corners, match them, and draw them between two images.
// image a, b: images to match.
// float sigma: gaussian for harris corner detector. Typical: 2
// float thresh: threshold for corner/no corner. Typical: 1-5
// int nms: window to perform nms on. Typical: 3
image find_and_draw_matches(image a, image b, float sigma, float thresh, int nms)
{
    int an = 0;
    int bn = 0;
    int mn = 0;
    descriptor *ad = harris_corner_detector(a, sigma, thresh, nms, &an);
    descriptor *bd = harris_corner_detector(b, sigma, thresh, nms, &bn);
    match *m = match_descriptors(ad, an, bd, bn, &mn);

    mark_corners(a, ad, an);
    mark_corners(b, bd, bn);
    image lines = draw_matches(a, b, m, mn, 0);

    free_descriptors(ad, an);
    free_descriptors(bd, bn);
    free(m);
    return lines;
}

// Find and draw corners on an image.
// image im: input image.
// float sigma: std. dev for harris.
// float thresh: threshold for cornerness.
// int nms: distance to look for local-maxes in response map.
void detect_and_draw_corners(image im, float sigma, float thresh, int nms)
{
    int n = 0;
    descriptor *d = harris_corner_detector(im, sigma, thresh, nms, &n);
    mark_corners(im, d, n);
}

// Apply a projective transformation to a point.
// matrix H: homography to project point.
// point p: point to project.
// returns: point projected using the homography.
point project_point(matrix H, point p)
{
    matrix c = make_matrix(3, 1);
    // TODO: project point p with homography H.
    // Remember that homogeneous coordinates are equivalent up to scalar.
    // Have to divide by.... something...
    c.data[0][0] = p.x;
    c.data[1][0] = p.y;
    c.data[2][0] = 1.0;
    matrix res = matrix_mult_matrix(H, c);
    float denom = res.data[2][0];
    point q = make_point(0, 0);
    q.x = res.data[0][0] / denom;
    q.y = res.data[1][0] / denom;
    free_matrix(res);
    free_matrix(c);
    return q;
}

// Calculate L2 distance between two points.
// point p, q: points.
// returns: L2 distance between them.
float point_distance(point p, point q)
{
    // TODO: should be a quick one.
    float dist = sqrt(pow(p.x - q.x, 2) + pow(p.y - q.y, 2));
    return dist;
}

// Count number of inliers in a set of matches. Should also bring inliers
// to the front of the array.
// matrix H: homography between coordinate systems.
// match *m: matches to compute inlier/outlier.
// int n: number of matches in m.
// float thresh: threshold to be an inlier.
// returns: number of inliers whose projected point falls within thresh of
//          their match in the other image. Should also rearrange matches
//          so that the inliers are first in the array. For drawing.
int model_inliers(matrix H, match *m, int n, float thresh)
{
    int i;
    int count = 0;
    match currmatch;
    point pprojected;
    float dist;
    // TODO: count number of matches that are inliers
    // i.e. distance(H*p, q) < thresh
    // Also, sort the matches m so the inliers are the first 'count' elements.
    for (i = 0; i < n; i++) {
      currmatch = m[i];
      pprojected = project_point(H, currmatch.p);
      dist = point_distance(pprojected, currmatch.q);
      if (dist <= thresh) {
        m[i] = m[count];
        m[count++] = currmatch;
      }
    }
      

    return count;
}

// Randomly shuffle matches for RANSAC.
// match *m: matches to shuffle in place.
// int n: number of elements in matches.
void randomize_matches(match *m, int n)
{
  int to_switch;
  match stash;
    // TODO: implement Fisher-Yates to shuffle the array.
    for (int i = n - 1; i > 0; i--) {
      to_switch = rand() % (i + 1);
      if (to_switch != i) {
      stash = m[i];
      m[i] = m[to_switch];
      m[to_switch] = stash;
      }
    }
}

// Computes homography between two images given matching pixels.
// match *matches: matching points between images.
// int n: number of matches to use in calculating homography.
// returns: matrix representing homography H that maps image a to image b.
matrix compute_homography(match *matches, int n)
{
    matrix M = make_matrix(n*2, 8);
    matrix b = make_matrix(n*2, 1);

    int i;
    for(i = 0; i < n; ++i){
        double x  = matches[i].p.x;
        double xp = matches[i].q.x;
        double y  = matches[i].p.y;
        double yp = matches[i].q.y;
        // TODO: fill in the matrices M and b.
        M.data[2*i][0] = x;
        M.data[2*i][1] = y;
        M.data[2*i][2] = 1.0;
        M.data[2*i][6] = - x * xp;
        M.data[2*i][7] = - y * xp;

        M.data[2*i+1][3] = x;
        M.data[2*i+1][4] = y;
        M.data[2*i+1][5] = 1.0;
        M.data[2*i+1][6] = - x * yp;
        M.data[2*i+1][7] = - y * yp;
        b.data[2*i][0] = xp;
        b.data[2*i + 1][0] = yp;
    }
    matrix a = solve_system(M, b);
    free_matrix(M); free_matrix(b); 

    // If a solution can't be found, return empty matrix;
    matrix none = {0};
    if(!a.data) return none;

    matrix H = make_matrix(3, 3);
    // TODO: fill in the homography H based on the result in a.
    H.data[0][0] = a.data[0][0];
    H.data[0][1] = a.data[1][0];
    H.data[0][2] = a.data[2][0];
    H.data[1][0] = a.data[3][0];
    H.data[1][1] = a.data[4][0];
    H.data[1][2] = a.data[5][0];
    H.data[2][0] = a.data[6][0];
    H.data[2][1] = a.data[7][0];
    H.data[2][2] = 1.0;


    free_matrix(a);
    return H;
}

// Stitches two images together using a projective transformation.
// image a, b: images to stitch.
// matrix H: homography from image a coordinates to image b coordinates.
// returns: combined image stitched together.
image combine_images(image a, image b, matrix H)
{
    matrix Hinv = matrix_invert(H);

    // Project the corners of image b into image a coordinates.
    point c1 = project_point(Hinv, make_point(0,0));
    point c2 = project_point(Hinv, make_point(b.w-1, 0));
    point c3 = project_point(Hinv, make_point(0, b.h-1));
    point c4 = project_point(Hinv, make_point(b.w-1, b.h-1));

    // Find top left and bottom right corners of image b warped into image a.
    point topleft, botright;
    botright.x = MAX(c1.x, MAX(c2.x, MAX(c3.x, c4.x)));
    botright.y = MAX(c1.y, MAX(c2.y, MAX(c3.y, c4.y)));
    topleft.x = MIN(c1.x, MIN(c2.x, MIN(c3.x, c4.x)));
    topleft.y = MIN(c1.y, MIN(c2.y, MIN(c3.y, c4.y)));

    // Find how big our new image should be and the offsets from image a.
    int dx = MIN(0, topleft.x);
    int dy = MIN(0, topleft.y);
    int w = MAX(a.w, botright.x) - dx;
    int h = MAX(a.h, botright.y) - dy;

    // Can disable this if you are making very big panoramas.
    // Usually this means there was an error in calculating H.
    /*[>if(w > 7000 || h > 7000){<]*/
        /*[>fprintf(stderr, "output too big, stopping\n");<]*/
        /*[>return copy_image(a);<]*/
    /*[>}<]*/

    int i,j,k;
    image c = make_image(w, h, a.c);
    
     /*Paste image a into the new image offset by dx and dy.*/
    for(k = 0; k < a.c; ++k){
        for(j = 0; j < a.h; ++j){
            for(i = 0; i < a.w; ++i){
              set_pixel(c, i - dx, j - dy, k, get_pixel(a, i, j, k));
            }
        }
    }

    // TODO: Paste in image b as well.
    // You should loop over some points in the new image (which? all?)
    // and see if their projection from a coordinates to b coordinates falls
    // inside of the bounds of image b. If so, use bilinear interpolation to
    // estimate the value of b at that projection, then fill in image c.
    point acoords;
    point bcoords;
    float x, y;
    for(j = 0; j < c.h; ++j){
        for(i = 0; i < c.w; ++i){
          acoords.x = i + dx;
          acoords.y = j + dy;
          bcoords = project_point(H, acoords);
          x = bcoords.x;
          y = bcoords.y;
          if ((round(x) >= 0) & (round(y) >= 0)&(round(x) < b.w) & (round(y) < b.h)){
            for(k = 0; k < a.c; ++k){
              set_pixel(c, i, j, k, nn_interpolate(b, x, y, k));
            }
          }
        }
    }
    free_matrix(Hinv);
    /*image c = make_image(1, 1, 1);*/
    return c;
}


// Calculates L1 distance between to floating point arrays.
// float *a, *b: arrays to compare.
// int n: number of values in each array.
// returns: l1 distance between arrays (sum of absolute differences).
float l1_distance(float *a, float *b, int n)
{
    float sum = 0;
    for(int i = 0; i < n; ++i) {
        sum += fabsf(a[i] - b[i]);
    }
    return sum;
}

// Finds best matches between descriptors of two images.
// descriptor *a, *b: array of descriptors for pixels in two images.
// int an, bn: number of descriptors in arrays a and b.
// int *mn: pointer to number of matches found, to be filled in by function.
// returns: best matches found. each descriptor in a should match with at most
//          one other descriptor in b.
match *match_descriptors(descriptor *a, int an, descriptor *b, int bn, int *mn)
{
    int i,j;

    // We will have at most an matches
    *mn = an;
    match *m = calloc(an, sizeof(match));

    // For every descriptor in a, find best match in b
    for(j = 0; j < an; ++j){
        float best_distance = INFINITY;
        int bind = 0;
        
        // Find the best match in b for descriptor j in a
        for(i = 0; i < bn; ++i){
            float distance = l1_distance(a[j].data, b[i].data, a[j].n);
            if(distance < best_distance){
                best_distance = distance;
                bind = i;
            }
        }
        
        // Record the match
        m[j].ai = j;
        m[j].bi = bind;
        m[j].p = a[j].p;
        m[j].q = b[bind].p;
        m[j].distance = best_distance;
    }

    // Make matches injective (one-to-one)
    int count = 0;
    int *seen = calloc(bn, sizeof(int));
    
    // Sort matches by distance using match_compare and qsort
    qsort(m, an, sizeof(match), match_compare);
    
    // Keep track of which elements in b we've used
    for(i = 0; i < an; ++i){
        if(!seen[m[i].bi]){
            seen[m[i].bi] = 1;
            m[count] = m[i];
            count++;
        }
    }
    // TODO: we want matches to be injective (one-to-one).
    // Sort matches based on distance using match_compare and qsort.
    // Then throw out matches to the same element in b. Use seen to keep track.
    // Each point should only be a part of one match.
    // Some points will not be in a match.
    // In practice just bring good matches to front of list, set *mn.
    *mn = count;
    free(seen);
    return m;
}

// Perform harris corner detection and extract features from the corners.
// image im: input image.
// float sigma: std. dev for harris.
// float thresh: threshold for cornerness.
// int nms: distance to look for local-maxes in response map.
// int *n: pointer to number of corners detected, should fill in.
// returns: array of descriptors of the corners in the image.
descriptor *harris_corner_detector(image im, float sigma, float thresh, int nms, int *n)
{
    // Calculate structure matrix
    image S = structure_matrix(im, sigma);

    // Estimate cornerness
    image R = cornerness_response(S);

    // Run NMS on the responses
    image Rnms = nms_image(R, nms);

    // Count number of responses over threshold
    int count = 0;
    for(int i = 0; i < Rnms.w * Rnms.h; ++i) {
        if(Rnms.data[i] > thresh) count++;
    }
    
    *n = count; // Set *n equal to number of corners in image
    descriptor *d = calloc(count, sizeof(descriptor));
    
    // Fill in array *d with descriptors of corners
    int idx = 0;
    for(int i = 0; i < Rnms.w * Rnms.h; ++i) {
        if(Rnms.data[i] > thresh) {
            d[idx] = describe_index(im, i);
            idx++;
        }
    }

    free_image(S);
    free_image(R);
    free_image(Rnms);
    return d;
}

// Perform RANdom SAmple Consensus to calculate homography for noisy matches.
// match *m: set of matches.
// int n: number of matches.
// float thresh: inlier/outlier distance threshold.
// int k: number of iterations to run.
// int cutoff: inlier cutoff to exit early.
// returns: matrix representing most common homography between matches.
matrix RANSAC(match *m, int n, float thresh, int k, int cutoff)
{
    int e;
    int best = 4;
    matrix curr_hmgphy = make_translation_homography(256, 0);
    matrix Hb = make_translation_homography(256, 0);
    // TODO: fill in RANSAC algorithm.
    // for k iterations:
    //     shuffle the matches
    //     compute a homography with a few matches (how many??)
    //     if new homography is better than old (how can you tell?):
    //         compute updated homography using all inliers
    //         remember it and how good it is
    //         if it's better than the cutoff:
    //             return it immediately
    // if we get to the end return the best homography
    for (int i = 0; i < k; i++) {
      randomize_matches(m, n);
      free_matrix(curr_hmgphy);
      curr_hmgphy = compute_homography(m, 4);
      if ((curr_hmgphy.cols >0) & (curr_hmgphy.rows > 0)) {
      e = model_inliers(curr_hmgphy, m, n, thresh);
      if (e > best) {
        free_matrix(Hb);
        Hb = compute_homography(m, e);
        e = model_inliers(Hb, m, n, thresh);
        if (e > cutoff) {
          free_matrix(curr_hmgphy);
          return Hb;
        }
        best = e;
      }
      }
    }
      free_matrix(curr_hmgphy);

    return Hb;
}

// Create a panoramam between two images.
// image a, b: images to stitch together.
// float sigma: gaussian for harris corner detector. Typical: 2
// float thresh: threshold for corner/no corner. Typical: 1-5
// int nms: window to perform nms on. Typical: 3
// float inlier_thresh: threshold for RANSAC inliers. Typical: 2-5
// int iters: number of RANSAC iterations. Typical: 1,000-50,000
// int cutoff: RANSAC inlier cutoff. Typical: 10-100
image panorama_image(image a, image b, float sigma, float thresh, int nms, float inlier_thresh, int iters, int cutoff)
{
    srand(10);
    int an = 0;
    int bn = 0;
    int mn = 0;
    
    // Calculate corners and descriptors
    descriptor *ad = harris_corner_detector(a, sigma, thresh, nms, &an);
    descriptor *bd = harris_corner_detector(b, sigma, thresh, nms, &bn);

    // Find matches
    match *m = match_descriptors(ad, an, bd, bn, &mn);

    // Run RANSAC to find the homography
    matrix H = RANSAC(m, mn, inlier_thresh, iters, cutoff);

    /*if(0){*/
        /*// Mark corners and matches between images*/
        /*mark_corners(a, ad, an);*/
        /*mark_corners(b, bd, bn);*/
        /*image inlier_matches = draw_inliers(a, b, H, m, mn, inlier_thresh);*/
        /*save_image(inlier_matches, "inliers");*/
        /*free_image(inlier_matches);*/
    /*}*/

    free_descriptors(ad, an);
    free_descriptors(bd, bn);
    free(m);

    // Stitch the images together with the homography
    image comb = combine_images(a, b, H);
    free_matrix(H);
    /*image comb = make_image(1, 1, 1);*/
    return comb;
}
