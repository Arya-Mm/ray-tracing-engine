#include <iostream>
#include <fstream>
#include <cmath>

#define WIDTH 800
#define HEIGHT 600

struct Vec3 {
    float x,y,z;

    __host__ __device__
    Vec3(float x=0,float y=0,float z=0):x(x),y(y),z(z){}

    __host__ __device__
    Vec3 operator+(const Vec3& v)const{return Vec3(x+v.x,y+v.y,z+v.z);}
    __host__ __device__
    Vec3 operator-(const Vec3& v)const{return Vec3(x-v.x,y-v.y,z-v.z);}
    __host__ __device__
    Vec3 operator*(float s)const{return Vec3(x*s,y*s,z*s);}

    __host__ __device__
    float dot(const Vec3& v)const{return x*v.x+y*v.y+z*v.z;}

    __host__ __device__
    Vec3 normalize()const{
        float m=sqrtf(x*x+y*y+z*z);
        return Vec3(x/m,y/m,z/m);
    }
};

struct Ray {
    Vec3 origin,dir;

    __host__ __device__
    Ray(Vec3 o,Vec3 d):origin(o),dir(d){}
};

struct Sphere {
    Vec3 center;
    float r;
    Vec3 color;

    __host__ __device__
    Sphere(Vec3 c,float r,Vec3 col):center(c),r(r),color(col){}

    __device__
    bool intersect(const Ray& ray,float& t,Vec3& normal){
        Vec3 oc = ray.origin - center;

        float a = ray.dir.dot(ray.dir);
        float b = 2*oc.dot(ray.dir);
        float c = oc.dot(oc)-r*r;

        float d = b*b-4*a*c;
        if(d<0) return false;

        t=(-b-sqrtf(d))/(2*a);
        if(t<0) return false;

        Vec3 hit = ray.origin + ray.dir*t;
        normal = (hit-center).normalize();

        return true;
    }
};

__device__
Vec3 trace(Ray ray, Sphere* spheres){
    float minT = 1e20;
    Vec3 normal;
    Sphere* hitObj = nullptr;

    for(int i=0;i<3;i++){
        float t;
        Vec3 n;
        if(spheres[i].intersect(ray,t,n) && t<minT){
            minT=t;
            hitObj=&spheres[i];
            normal=n;
        }
    }

    if(!hitObj) return Vec3(0.2,0.7,1);

    Vec3 hit = ray.origin + ray.dir*minT;

    Vec3 lightPos(5,5,-5);
    Vec3 lightDir = (lightPos-hit).normalize();

    float diff = fmaxf(0.0f, normal.dot(lightDir));

    return hitObj->color * diff;
}

__global__
void render(Vec3* fb, Sphere* spheres){
    int x = threadIdx.x + blockIdx.x * blockDim.x;
    int y = threadIdx.y + blockIdx.y * blockDim.y;

    if(x>=WIDTH || y>=HEIGHT) return;

    float u = (2.0f*(x+0.5f)/WIDTH-1.0f);
    float v = (1.0f-2.0f*(y+0.5f)/HEIGHT);

    Ray ray(Vec3(0,0,0), Vec3(u,v,-1).normalize());

    Vec3 col = trace(ray, spheres);

    fb[y*WIDTH+x] = col;
}

int main(){
    size_t fb_size = WIDTH * HEIGHT * sizeof(Vec3);

    Vec3* fb;
    cudaMallocManaged(&fb, fb_size);

    Sphere* spheres;
    cudaMallocManaged(&spheres, 3*sizeof(Sphere));

    spheres[0] = Sphere(Vec3(0,0,-5),1,Vec3(1,0,0));
    spheres[1] = Sphere(Vec3(2,0,-6),1,Vec3(0,1,0));
    spheres[2] = Sphere(Vec3(-2,0,-6),1,Vec3(0,0,1));

    dim3 threads(16,16);
    dim3 blocks(WIDTH/16, HEIGHT/16);

    render<<<blocks,threads>>>(fb, spheres);
    cudaDeviceSynchronize();

    std::ofstream img("output.ppm");
    img<<"P3\n"<<WIDTH<<" "<<HEIGHT<<"\n255\n";

    for(int i=0;i<WIDTH*HEIGHT;i++){
        int r = fminf(255, fb[i].x*255);
        int g = fminf(255, fb[i].y*255);
        int b = fminf(255, fb[i].z*255);

        img<<r<<" "<<g<<" "<<b<<" ";
    }

    img.close();

    cudaFree(fb);
    cudaFree(spheres);

    std::cout<<"Rendered with GPU → output.ppm\n";
}