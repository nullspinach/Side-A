// Afterglow. Four seconds of RGB24 frames at 168 x 168, 10 fps.
// Pipe stdout to FFmpeg using the command in docs/covers.md.
#include <math.h>
#include <stdio.h>
#include <stdint.h>
#ifdef _WIN32
#include <fcntl.h>
#include <io.h>
#endif

static const double tau = 6.283185307179586;
static double clamp(double x) { return x < 0 ? 0 : x > 1 ? 1 : x; }
static double glow(double x) { return exp(-x*x); }
static uint8_t frame[168][168][3];

int main(void) {
#ifdef _WIN32
    _setmode(_fileno(stdout), _O_BINARY);
#endif
    for (int f=0; f<40; ++f) {
        double t = tau*f/40;
        for (int j=0; j<168; ++j) for (int i=0; i<168; ++i) {
            double x=(i-84)/84., y=(j-84)/84.;
            double d=hypot(x,y+.18);
            double aura=glow(d*1.6);
            double r=.025+.39*aura, g=.06+.18*aura, b=.085+.10*aura;
            if (d<.603) {
                double h=clamp((y+.78)/1.16);
                r=1; g=.95-.66*h; b=.54-.39*h;
                if (y>-.18 && fmod((y+.18)*84+f*.5,5)<(y+.18)*3) {
                    r*=.2; g*=.25; b*=.35;
                }
            }
            // The foreground ridges travel at independent integer loop rates.
            for (int k=0;k<13;k++) {
                double a=.22+k*.065-.27*glow((x+.53-.11*sin(t)) * 3)
                         -.38*glow((x-.61+.08*cos(t))*3.4)
                         +.042*sin(11*x+2*t+k*.52)+.018*cos(22*x-t+k*.5);
                if(y<a-.012)continue;
                double line=glow((y-a)*76);
                double shade=.34+.55*(1.-k/14.);
                r=.025+line*.66*shade; g=.084+line*shade; b=.104+line*.39*shade;
            }
            double star=0;
            for(int n=0;n<10;n++){
                double u=x-.88*cos(n*5.78+.12*tau),v=y+.83-.09*(n%5)-.028*sin(t+n);
                star+=glow(u*135)*glow(v*56)+glow(u*56)*glow(v*135);
            }
            frame[j][i][0]=255*clamp(r+star);
            frame[j][i][1]=255*clamp(g+star);
            frame[j][i][2]=255*clamp(b+star);
        }
        if (fwrite(frame,1,sizeof frame,stdout)!=sizeof frame) return 1;
    }
    return 0;
}
