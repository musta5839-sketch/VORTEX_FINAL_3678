
#include <math.h>
static double phase=0;
short generateTone(double freq){
 phase+=2.0*M_PI*freq/44100.0;
 return (short)(sin(phase)*3000);
}
