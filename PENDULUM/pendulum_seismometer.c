#include <stdio.h>
#include <math.h>
#define PI 3.141592653589793
#define G 9.81

typedef struct { double th, w; } State;

State deriv(double t, State s, double L, double zeta, double Om, double Y) {
    State d;
    double wn = sqrt(G / L); // Menghitung frekuensi alami sudut pendulum
    double ag = -Om * Om * Y * sin(Om * t); // Menghitung percepatan tanah berdasarkan getaran sinusoidal
    d.th = s.w; // Menyatakan bahwa turunan sudut adalah kecepatan sudut
    d.w = -2*zeta*wn*s.w - wn*wn*s.th - ag/L; // Penerapan persamaan gerak pendulum yang sudah kita turunkan
    return d;
}
State plus(State a, State b, double h) {
    State r = {a.th+h*b.th, a.w+h*b.w};
    return r;
}
State rk4(double t, State s, double h, double L, double z, double Om, double Y) {
    State k1=deriv(t,s,L,z,Om,Y);
    State k2=deriv(t+h/2,plus(s,k1,h/2),L,z,Om,Y);
    State k3=deriv(t+h/2,plus(s,k2,h/2),L,z,Om,Y);
    State k4=deriv(t+h,plus(s,k3,h),L,z,Om,Y);
    State r;
    r.th=s.th+h*(k1.th+2*k2.th+2*k3.th+k4.th)/6;
    r.w=s.w+h*(k1.w+2*k2.w+2*k3.w+k4.w)/6;
    return r;
}
int main(void) {
    double L,zeta,f,Y,dt,duration,wn,fn,Om,t,maxx=0;
    long n,i;
    State s={0,0};
    printf("PENDULUM SEISMOMETER - RK4\n");
    printf("Panjang L (m): "); 
    if(scanf("%lf",&L)!=1 || L<=0) 
    return 1;
    printf("Rasio redaman zeta (mis. 0.1): "); 
    if(scanf("%lf",&zeta)!=1 || zeta<0) 
    return 1;
    printf("Frekuensi tanah f (Hz): "); 
    if(scanf("%lf",&f)!=1 || f<0) 
    return 1;
    printf("Amplitudo tanah Y (m, mis. 0.01): "); 
    if(scanf("%lf",&Y)!=1 || Y<0) 
    return 1;
    printf("Langkah waktu dt (s, mis. 0.001): "); 
    if(scanf("%lf",&dt)!=1 || dt<=0) 
    return 1;
    printf("Durasi (s, mis. 20): "); 
    if(scanf("%lf",&duration)!=1 || duration<=0) 
    return 1;

    if(dt>duration) { 
        puts("dt harus <= durasi."); return 1; 
    }
    n=(long)ceil(duration/dt);
    if(n>5000000L) { 
        puts("Terlalu banyak langkah; perbesar dt."); return 1; 
    }
    wn=sqrt(G/L); fn=wn/(2*PI); Om=2*PI*f;

    FILE *fp=fopen("pendulum_output.csv","w");
    if(!fp) { 
        puts("Tidak bisa membuat CSV."); return 1; 
    }
    fprintf(fp,"time_s,ground_displacement_m,ground_acceleration_m_s2,theta_rad,theta_dot_rad_s,relative_displacement_m\n");
    for(i=0;i<=n;i++) {
        double h,yg,ag,x;
        t=(i==n)?duration:i*dt;
        yg=Y*sin(Om*t); ag=-Om*Om*Y*sin(Om*t); x=L*s.th;
        fprintf(fp,"%.8f,%.12e,%.12e,%.12e,%.12e,%.12e\n",t,yg,ag,s.th,s.w,x);
        if(fabs(x)>maxx) maxx=fabs(x);
        if(i<n) { h=(t+dt>duration)?duration-t:dt; s=rk4(t,s,h,L,zeta,Om,Y); }
    }
    fclose(fp);
    printf("\nFrekuensi alami = %.5f Hz\nPeriode alami = %.5f s\n",fn,1/fn);
    printf("Simpangan relatif maksimum = %.8e m\n",maxx);
    puts("Data disimpan di pendulum_output.csv");
    return 0;
}
