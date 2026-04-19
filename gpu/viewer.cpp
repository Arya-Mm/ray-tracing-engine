#define _USE_MATH_DEFINES
#include <cmath>
#include <GLFW/glfw3.h>
#include <cmath>
#include <vector>
#include <iostream>
using namespace std;

// ================= VECTOR =================
struct Vec3 {
    float x,y,z;
    Vec3(float x=0,float y=0,float z=0):x(x),y(y),z(z){}
    const float PI = 3.1415926535f;
    Vec3 operator+(const Vec3& v)const{return Vec3(x+v.x,y+v.y,z+v.z);}
    Vec3 operator-(const Vec3& v)const{return Vec3(x-v.x,y-v.y,z-v.z);}
    Vec3 operator*(float s)const{return Vec3(x*s,y*s,z*s);}

    float dot(const Vec3& v)const{return x*v.x+y*v.y+z*v.z;}

    Vec3 normalize()const{
        float m=sqrt(x*x+y*y+z*z);
        return Vec3(x/m,y/m,z/m);
    }
};

// ================= RAY =================
struct Ray {
    Vec3 origin,dir;
    Ray(Vec3 o,Vec3 d):origin(o),dir(d){}
};

// ================= SPHERE =================
struct Sphere {
    Vec3 center;
    float r;
    Vec3 color;

    Sphere(Vec3 c,float r,Vec3 col){
        center=c; this->r=r; color=col;
    }

    bool intersect(const Ray& ray,float& t,Vec3& normal){
        Vec3 oc = ray.origin-center;

        float a = ray.dir.dot(ray.dir);
        float b = 2*oc.dot(ray.dir);
        float c = oc.dot(oc)-r*r;

        float d = b*b-4*a*c;
        if(d<0) return false;

        t = (-b - sqrt(d))/(2*a);
        if(t<0) return false;

        Vec3 hit = ray.origin + ray.dir*t;
        normal = (hit-center).normalize();
        return true;
    }
};

// ================= GLOBAL =================
vector<Sphere> spheres;

// ================= CAMERA =================
Vec3 camPos(0,0,0);
float yaw = -90.0f;
float pitch = 0.0f;
float speed = 0.05f;

// ================= INPUT =================
void processInput(GLFWwindow* window){
    Vec3 front(
        cos(yaw * M_PI/180.0) * cos(pitch * M_PI/180.0),
        sin(pitch * M_PI/180.0),
        sin(yaw * M_PI/180.0) * cos(pitch * M_PI/180.0)
    );

    front = front.normalize();
    Vec3 right(front.z, 0, -front.x);

    if(glfwGetKey(window, GLFW_KEY_W)==GLFW_PRESS)
        camPos = camPos + front*speed;

    if(glfwGetKey(window, GLFW_KEY_S)==GLFW_PRESS)
        camPos = camPos - front*speed;

    if(glfwGetKey(window, GLFW_KEY_A)==GLFW_PRESS)
        camPos = camPos - right*speed;

    if(glfwGetKey(window, GLFW_KEY_D)==GLFW_PRESS)
        camPos = camPos + right*speed;
}

// ================= MOUSE =================
void mouse_callback(GLFWwindow* window,double xpos,double ypos){
    static float lastX=400,lastY=300;
    float sensitivity=0.1;

    float xoffset = xpos-lastX;
    float yoffset = lastY-ypos;

    lastX=xpos;
    lastY=ypos;

    xoffset*=sensitivity;
    yoffset*=sensitivity;

    yaw += xoffset;
    pitch += yoffset;

    if(pitch>89) pitch=89;
    if(pitch<-89) pitch=-89;
}

// ================= TRACE =================
Vec3 trace(const Ray& ray){
    float minT = 1e9;
    Sphere* hitObj=nullptr;
    Vec3 normal;

    for(auto& s:spheres){
        float t; Vec3 n;
        if(s.intersect(ray,t,n) && t<minT){
            minT=t;
            hitObj=&s;
            normal=n;
        }
    }

    if(!hitObj) return Vec3(0.2,0.7,1);

    Vec3 hit = ray.origin + ray.dir*minT;

    Vec3 lightPos(5,5,-5);
    Vec3 lightDir = (lightPos-hit).normalize();

    float diff = max(0.0f, normal.dot(lightDir));

    return hitObj->color * diff;
}

// ================= MAIN =================
int main(){
    int width=800,height=600;

    glfwInit();
    GLFWwindow* window = glfwCreateWindow(width,height,"Ray Tracer",NULL,NULL);
    glfwMakeContextCurrent(window);

    glfwSetCursorPosCallback(window, mouse_callback);

    // scene
    spheres.push_back(Sphere(Vec3(0,0,-5),1,Vec3(1,0,0)));
    spheres.push_back(Sphere(Vec3(2,0,-6),1,Vec3(0,1,0)));
    spheres.push_back(Sphere(Vec3(-2,0,-6),1,Vec3(0.5,0.7,1)));

    while(!glfwWindowShouldClose(window)){

        processInput(window);

        glClear(GL_COLOR_BUFFER_BIT);

        glBegin(GL_POINTS);

        Vec3 front(
            cos(yaw * M_PI/180.0) * cos(pitch * M_PI/180.0),
            sin(pitch * M_PI/180.0),
            sin(yaw * M_PI/180.0) * cos(pitch * M_PI/180.0)
        );

        front = front.normalize();

        for(int y=0;y<height;y++){
            for(int x=0;x<width;x++){

                float u = (2*(x+0.5)/width - 1);
                float v = (1-2*(y+0.5)/height);

                Vec3 rayDir = Vec3(u,v,-1).normalize();

                // rotate ray with camera
                rayDir = Vec3(
                    rayDir.x*front.x,
                    rayDir.y*front.y,
                    rayDir.z*front.z
                ).normalize();

                Ray ray(camPos, rayDir);

                Vec3 col = trace(ray);

                glColor3f(col.x,col.y,col.z);
                glVertex2f(u,v);
            }
        }

        glEnd();

        glfwSwapBuffers(window);
        glfwPollEvents();
    }

    glfwTerminate();
}