#include <iostream>
#include <fstream>
#include <cmath>
#include <vector>
#include <algorithm>
using namespace std;

// ================= VECTOR =================
struct Vec3 {
    float x,y,z;
    Vec3(float x=0,float y=0,float z=0):x(x),y(y),z(z){}

    Vec3 operator+(const Vec3& v)const{return Vec3(x+v.x,y+v.y,z+v.z);}
    Vec3 operator-(const Vec3& v)const{return Vec3(x-v.x,y-v.y,z-v.z);}
    Vec3 operator*(float s)const{return Vec3(x*s,y*s,z*s);}
    Vec3 operator/(float s)const{return Vec3(x/s,y/s,z/s);}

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

// ================= LIGHT =================
struct Light {
    Vec3 pos;
    float intensity;
    Light(Vec3 p,float i):pos(p),intensity(i){}
};

// ================= OBJECT =================
struct Object {
    Vec3 color;
    float reflectivity;
    virtual bool intersect(const Ray&,float&,Vec3&) = 0;
};

// ================= SPHERE =================
struct Sphere: Object {
    Vec3 center;
    float r;

    Sphere(Vec3 c,float r,Vec3 col,float refl){
        center=c;
        this->r=r;
        color=col;
        reflectivity=refl;
    }

    bool intersect(const Ray& ray,float& t,Vec3& normal) override {
        Vec3 oc = ray.origin - center;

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

// ================= PLANE =================
struct Plane: Object {
    Vec3 point,normalVec;

    Plane(Vec3 p,Vec3 n,Vec3 col){
        point=p;
        normalVec=n.normalize();
        color=col;
        reflectivity=0;
    }

    bool intersect(const Ray& ray,float& t,Vec3& normal) override {
        float denom = normalVec.dot(ray.dir);
        if(fabs(denom)>1e-6){
            t = (point-ray.origin).dot(normalVec)/denom;
            if(t>=0){
                normal = normalVec;
                return true;
            }
        }
        return false;
    }
};

// ================= BVH =================
struct BVHNode{
    Object* obj;
    BVHNode* left;
    BVHNode* right;
};

BVHNode* buildBVH(vector<Object*>& objs){
    if(objs.size()==1){
        return new BVHNode{objs[0],nullptr,nullptr};
    }

    sort(objs.begin(), objs.end(), [](Object* a, Object* b){
        Sphere* sa = dynamic_cast<Sphere*>(a);
        Sphere* sb = dynamic_cast<Sphere*>(b);
        return sa->center.x < sb->center.x;
    });

    int mid = objs.size()/2;

    vector<Object*> left(objs.begin(),objs.begin()+mid);
    vector<Object*> right(objs.begin()+mid,objs.end());

    return new BVHNode{
        nullptr,
        buildBVH(left),
        buildBVH(right)
    };
}

bool intersectBVH(BVHNode* node,const Ray& ray,float& t,Object*& hit,Vec3& normal){
    if(!node) return false;

    if(node->obj){
        return node->obj->intersect(ray,t,normal);
    }

    float t1=1e9,t2=1e9;
    Vec3 n1,n2;
    Object* h1=nullptr;
    Object* h2=nullptr;

    bool left = intersectBVH(node->left,ray,t1,h1,n1);
    bool right = intersectBVH(node->right,ray,t2,h2,n2);

    if(left && (!right || t1<t2)){
        t=t1; hit=h1; normal=n1; return true;
    }
    if(right){
        t=t2; hit=h2; normal=n2; return true;
    }

    return false;
}

// ================= GLOBAL =================
vector<Object*> objects;
vector<Light> lights;
BVHNode* root;

// ================= TRACE =================
Vec3 trace(const Ray& ray,int depth){
    if(depth>3) return Vec3(0,0,0);

    float t;
    Object* hitObj=nullptr;
    Vec3 normal;

    if(!intersectBVH(root,ray,t,hitObj,normal))
        return Vec3(0.2,0.7,1);

    Vec3 hit = ray.origin + ray.dir*t;

    Vec3 finalColor(0,0,0);

    for(auto& light:lights){
        Vec3 lightDir = (light.pos-hit).normalize();

        float shadowFactor = 0;
        int samples = 4;

        for(int i=0;i<samples;i++){
            Vec3 jitter(
                ((rand()%100)/100.0-0.5)*0.2,
                ((rand()%100)/100.0-0.5)*0.2,
                ((rand()%100)/100.0-0.5)*0.2
            );

            Ray shadowRay(hit+normal*0.001,(light.pos+jitter-hit).normalize());

            bool blocked=false;
            for(auto obj:objects){
                float tt; Vec3 nn;
                if(obj->intersect(shadowRay,tt,nn)){
                    blocked=true;
                    break;
                }
            }

            if(!blocked) shadowFactor += 1;
        }

        shadowFactor /= samples;

        float diff = max(0.0f, normal.dot(lightDir));

        finalColor = finalColor + hitObj->color * diff * shadowFactor * light.intensity;
    }

    Vec3 reflectDir = ray.dir - normal*2*ray.dir.dot(normal);
    Vec3 reflectColor = trace(Ray(hit+normal*0.001,reflectDir.normalize()),depth+1);

    return finalColor*(1-hitObj->reflectivity) + reflectColor*hitObj->reflectivity;
}

// ================= MAIN =================
int main(){
    int width=800, height=600;

    ofstream img("output.ppm");
    img<<"P3\n"<<width<<" "<<height<<"\n255\n";

    // scene
    objects.push_back(new Sphere(Vec3(0,0,-5),1,Vec3(1,0,0),0.5));
    objects.push_back(new Sphere(Vec3(2,0,-6),1,Vec3(0,1,0),0.3));
    objects.push_back(new Sphere(Vec3(-2,0,-6),1,Vec3(0.5,0.7,1),0.1));
    objects.push_back(new Plane(Vec3(0,-1,0),Vec3(0,1,0),Vec3(1,1,1)));

    lights.push_back(Light(Vec3(5,5,-5),1.0));
    lights.push_back(Light(Vec3(-5,3,-3),0.7));

    root = buildBVH(objects);

    Vec3 cam(0,0,0);

    for(int j=0;j<height;j++){
        for(int i=0;i<width;i++){

            float x=(2*(i+0.5)/width-1);
            float y=(1-2*(j+0.5)/height);

            Vec3 dir = Vec3(x,y,-1).normalize();

            Vec3 col = trace(Ray(cam,dir),0);

            int r=min(255,int(col.x*255));
            int g=min(255,int(col.y*255));
            int b=min(255,int(col.z*255));

            img<<r<<" "<<g<<" "<<b<<" ";
        }
        img<<"\n";
    }

    img.close();

    cout<<"Rendered → output.ppm\n";
}