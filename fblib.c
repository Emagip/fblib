/*Includes*/
#include <stdlib.h>
#include <unistd.h>
#include <stdio.h>
#include <fcntl.h>
#include <linux/fb.h>
#include <sys/mman.h>
#include <sys/ioctl.h>
#include <math.h>
#include <complex.h>

#define un_degre 0.017453292

#define _USE_MATH_DEFINES //on demande l'import des constantes de la lib math, notament pi

/*Functions prototypes*/
void init_framebuffer();
void close_framebuffer();
int draw(int, int, int, int, int, int, int);
int draw_line(int, int, int, int, int, int, int, int);
int draw_pixel(int, int, int, int, int);
int draw_circle(int, int, int, int, int, int);
int draw_arc(float, float, float, float, float, int, int, int);
int fill_screen(int, int, int);
int fill_fast(int, int, int);
float degrad(float);
float radeg(float);
int mandel(int);

static int fbfd = 0;   // Framebuffer file descriptor
static struct fb_var_screeninfo vinfo;
static struct fb_fix_screeninfo finfo;
static long int screensize = 0;
static char *fbp = 0; // Framebuffer pointer

void init_framebuffer() {
  if (fbfd == 0) {
    fbfd = open("/dev/fb0", O_RDWR);
    ioctl(fbfd, FBIOGET_FSCREENINFO, &finfo);
    ioctl(fbfd, FBIOGET_VSCREENINFO, &vinfo);
    screensize = vinfo.xres * vinfo.yres * vinfo.bits_per_pixel / 8;
    fbp = (char *)mmap(0, screensize, PROT_READ | PROT_WRITE, MAP_SHARED, fbfd, 0);
  }
}

void close_framebuffer() {
  if (fbfd != 0) {
    munmap(fbp, screensize);
    close(fbfd);
    fbfd = 0;
  }
}

/*Actual Functions*/
int draw(int x1, int y1, int x2, int y2, int r, int g, int b){
	/*Routine used to draw a filled rectangle of any size
	on the screen via the framebuffer.*/
	long int location = 0;
	int x;
	int y;

	for (y = y1; y < y2; y++){
		for (x = x1; x < x2; x++) {
			
			// Complex location math that i don't really understand
			location = (x + vinfo.xoffset) * (vinfo.bits_per_pixel / 8) + (y + vinfo.yoffset) * finfo.line_length;
			
			// Then we set the color and position of one pixel
			unsigned short int t = r << 11 | g << 5 | b;
			*((unsigned short int*)(fbp + location)) = t;
		}
	}
	return 0;
}

int draw_pixel(int x, int y, int r, int g, int b){
	/*Same as before, but this time we draw a single pixel*/
	long int location = 0;

	// We do some complex pixel location math that i don't really understand
	location = (x + vinfo.xoffset) * (vinfo.bits_per_pixel / 8) + (y + vinfo.yoffset) * finfo.line_length;
		
	// Then we set the color and position of one pixel
	unsigned short int t = r << 11 | g << 5 | b;
	*((unsigned short int*)(fbp + location)) = t;
	return 0;
}

int draw_line(int x1, int y1, int x2, int y2, int thickness, int r, int g, int b){
	/*A simple line drawing function that uses the bresenham's algorithm*/
	int x; int y;
	int dx = x2-x1;
	int dy = y2-y1;
	int d = (2*dy) - dx;
	y = y1;
	for (x = x1; x < x2; x++){
		int i;
		for (i = 0; i <= thickness; i++){
			draw_pixel(x+i, y, r, g, b);
		}
		//draw(x, y, x+thickness, y, r, g, b);
		if (d > 0) {
			y = y+1;
			d = d - (2*dx);
		}
		d = d + (2*dy);
	}
  return 0;
}

int draw_circle(int RealX, int RealY, int radius,int r, int g, int b){
	/*Function to draw a circle using the midpoint circle algorithm and the previously defined draw_pixel*/
	int t1 = radius / 16;
	int t2;
	int x = radius;
	int y = 0;
	while (x > y) {
		draw_pixel(RealX + x, RealY + y, r, g, b);
		draw_pixel(RealX + x, RealY - y, r, g, b);
		draw_pixel(RealX - x, RealY + y, r, g, b);
		draw_pixel(RealX - x, RealY - y, r, g, b);
		draw_pixel(RealX + y, RealY + x, r, g, b);
		draw_pixel(RealX + y, RealY - x, r, g, b);
		draw_pixel(RealX - y, RealY + x, r, g, b);
		draw_pixel(RealX - y, RealY - x, r, g, b);
		
		y = y + 1;
		t1 = t1 + y;
		t2 = t1 - x;
		if (t2 >= 0) {
			t1 = t2;
			x = x - 1;
		}
	}
  return 0;
}

int draw_arc(float x1, float y1, float sa, float ea, float radius, int r, int g, int b){
	/*Function used to draw an arc, using (i think) a derivative of bresenham's and the midpoint circle algorithms*/
	float i;
	float xs,ys,xe,ye;
	xs =x1+radius*cos(sa);
	ys = y1+radius*sin(sa);
	xe = x1+radius*cos(ea);
	ye = y1+radius*sin(ea);
	for (i=sa; i < ea; i+=un_degre){
		draw_pixel(x1+(radius*cos(i)),y1+(radius*sin(i)),r,g,b);
	}
  return 0;
}

int fill_screen(int r, int g, int b){
  long int location = 0;
  for (int x = 0; x < vinfo.xres; x++){
    for (int y = 0; y < vinfo.yres; y++){
      location = (x + vinfo.xoffset) * (vinfo.bits_per_pixel / 8) + (y + vinfo.yoffset) * finfo.line_length;
      unsigned short int t = r << 11 | g << 5 | b;
      *((unsigned short int*)(fbp + location)) = t;
    }
  }
  return 0;
}

int fill_fast(int r, int g, int b){
  unsigned short int t = r << 11 | g << 5 | b;
  memset(fbp, t, screensize);
  return 0;
}

float degrad(float deg_in){
	// A simple conversion from degrees to radians
	return (deg_in * M_PI)/180;
}

float radeg(float rad_in){
	// A simple conversion from radians to degrees
	return (rad_in * 180)/M_PI;
}

int mandel(int N){
  for (int x = 0; x<vinfo.xres; x++){
    for (int y = 0; y<vinfo.yres; y++){
      double complex z = 0 + 0 * I;
      double complex c = (3.5 * x / (vinfo.xres - 1) - 2.5) + (-2.5 * y / (vinfo.yres - 1) + 1.25) * I;
      int i = 0;
      while ((i < N) && (cabs(z) < 2)){
        i++;
        z = z * z + c;
      int rgb = (255*i/N);
      int r = ((rgb*31)/255);
      int g = (((rgb*0.75)*62)/255);
      int b = (((rgb*0.25)*31)/255);
      draw_pixel(y,x,r,g,b);
      }
    }
  }
  return 0;
}

void main(){  
  init_framebuffer();
  fill_screen(0,0,0);
  int red = 0;
  int blue = 0;
  int block_incr = 1;
  int block = 0;
  for (int y = 0; y < 480; y++){
    for (int x = 0; x < 480; x++){
      draw_pixel(x, y, (red*256)/480, (block * 63) / 64, (blue*256)/480);
      red ++;
      if (red == 60){
        red = 0;
        if (block_incr == 1){
          block ++;
        }
      }
    }
    block_incr = 0;
    blue ++;
    if (blue == 480){
      blue = 0;
      block_incr = 1;
    }
  }
  close_framebuffer();
}
