// Reproject the original DCC vertex paint and normals onto the UV1 of each
// game mesh. The project owns both originals. Reads Gloam.ExportFinish pairs.
// Build Tools\finish_build.cmd and run Tools\finish_bake.ps1. Never writes a uasset.
#define NOMINMAX
#include <windows.h>
#include <wincodec.h>
#include <wrl/client.h>
#include <embree4/rtcore.h>
#include <omp.h>
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <stdexcept>
#include <vector>
#include <chrono>
namespace fs=std::filesystem;
using namespace std;
using Microsoft::WRL::ComPtr;
using U=uint32_t;
using B=uint8_t;
struct Vec { float x,y,z;
    Vec operator+(Vec b) const{return {x+b.x,y+b.y,z+b.z};}
    Vec operator-(Vec b) const{return {x-b.x,y-b.y,z-b.z};}
    Vec operator*(float s) const{return {x*s,y*s,z*s};}
    float dot(Vec b) const{return x*b.x+y*b.y+z*b.z;}
    Vec unit() const{float d=dot(*this);return d<1.e-15f?Vec{0,0,1}:*this*(1/sqrtf(d));}
};
struct RGBA {float r,g,b,a;
    RGBA operator+(RGBA x) const{return {r+x.r,g+x.g,b+x.b,a+x.a};}
    RGBA operator*(float x) const{return {r*x,g*x,b*x,a*x};}
    float diff(RGBA o) const{return fabsf(r-o.r)+fabsf(g-o.g)+fabsf(b-o.b)+fabsf(a-o.a);}
};
static B quant(float n){return B(clamp(int(n+.5f),0,255));}
struct Pixel { B b,g,r,a;
    RGBA color()const{return {float(r),float(g),float(b),float(a)};}
    Vec norm()const{return Vec{r-127.5f,g-127.5f,b-127.5f}.unit();}
    static Pixel from(RGBA c){return {quant(c.b),quant(c.g),quant(c.r),quant(c.a)};}
    static Pixel from(Vec v){return {quant(127.5f*(v.z+1)),quant(127.5f*(v.y+1)),quant(127.5f*(v.x+1)),255};}
};
struct Vtx { Vec p,n; float u,v; Pixel c; };
static_assert(sizeof(Vtx)==36);
template<class T> T read(ifstream& f){T x;f.read((char*)&x,sizeof(T));return x;}
template<class T> void readvec(ifstream& f,vector<T>& a,size_t n){a.resize(n);f.read((char*)a.data(),n*sizeof(T));}
static void check(bool ok,const string& msg){if(!ok)throw runtime_error(msg);}
struct Shape {
    vector<Vtx> v; vector<U> ix; Vec lo{1e9f,1e9f,1e9f},hi{-1e9f,-1e9f,-1e9f};
    explicit Shape(ifstream& f){
        U count=read<U>(f),n=read<U>(f),col=read<U>(f),channels=read<U>(f);
        check(count>2 && count<30000000 && n%3==0 && n<50000000 && col==count && channels<10,"bad mesh");
        readvec(f,v,count); readvec(f,ix,n);
        for(U i:ix)check(i<count,"index out of bounds");
        for(auto& x:v){
            Vec p=x.p;
            lo=Vec{min(lo.x,p.x), min(lo.y,p.y), min(lo.z,p.z)};
            hi=Vec{max(hi.x,p.x), max(hi.y,p.y), max(hi.z,p.z)};
        }
    }
    const Vtx& at(size_t face,int corner) const { return v[ix[face*3+corner]]; }
    float edge()const{Vec d=hi-lo;return max({d.x,d.y,d.z});}
};
struct Image {
    int w,h;vector<Pixel> p;
    Image(int side,Pixel fill):w(side),h(side),p(size_t(w)*h,fill){}
    explicit Image(ifstream& f){
        w=read<int>(f);h=read<int>(f);
        check(w>0&&w<=8192&&h==w,"bad texture");readvec(f,p,size_t(w)*h);
    }
    Pixel at(float u,float v) const {return p[size_t(clamp(int(v*h),0,h-1))*w+clamp(int(u*w),0,w-1)];}
    void write(fs::path path,bool alpha) const {
        ComPtr<IWICImagingFactory> fac; ComPtr<IWICStream> file;
        ComPtr<IWICBitmapEncoder> enc; ComPtr<IWICBitmapFrameEncode> frame; ComPtr<IPropertyBag2> params;
        auto ok=[](HRESULT hr){check(SUCCEEDED(hr),"WIC failed "+to_string(hr));};
        ok(CoCreateInstance(CLSID_WICImagingFactory,nullptr,CLSCTX_INPROC_SERVER,IID_PPV_ARGS(fac.GetAddressOf())));
        ok(fac->CreateStream(&file));ok(file->InitializeFromFilename(path.c_str(),GENERIC_WRITE));
        ok(fac->CreateEncoder(GUID_ContainerFormatPng,nullptr,&enc));ok(enc->Initialize(file.Get(),WICBitmapEncoderNoCache));
        ok(enc->CreateNewFrame(&frame,&params)); ok(frame->Initialize(params.Get()));
        ok(frame->SetSize(w,h));WICPixelFormatGUID format=alpha?GUID_WICPixelFormat32bppBGRA:GUID_WICPixelFormat24bppBGR;
        ok(frame->SetPixelFormat(&format));
        check(IsEqualGUID(format,alpha?GUID_WICPixelFormat32bppBGRA:GUID_WICPixelFormat24bppBGR),"format substitution");
        if(alpha) ok(frame->WritePixels(h,w*4,w*h*4,(BYTE*)p.data()));
        else {
            vector<B> rgb(p.size()*3);
            for(size_t i=0;i<p.size();++i){rgb[3*i]=p[i].b;rgb[3*i+1]=p[i].g;rgb[3*i+2]=p[i].r;}
            ok(frame->WritePixels(h,w*3,w*h*3,rgb.data()));
        }
        ok(frame->Commit());ok(enc->Commit());
    }
};
struct Tree {
    RTCScene scene;const Shape& geo;
    Tree(RTCDevice dev,const Shape& original):geo(original){
        scene=rtcNewScene(dev);
        auto g=rtcNewGeometry(dev,RTC_GEOMETRY_TYPE_TRIANGLE);
        rtcSetSharedGeometryBuffer(g,RTC_BUFFER_TYPE_VERTEX,0,RTC_FORMAT_FLOAT3,geo.v.data(),0,sizeof(Vtx),geo.v.size());
        rtcSetSharedGeometryBuffer(g,RTC_BUFFER_TYPE_INDEX,0,RTC_FORMAT_UINT3,geo.ix.data(),0,12,geo.ix.size()/3);
        rtcCommitGeometry(g);rtcAttachGeometry(scene,g);rtcReleaseGeometry(g);rtcCommitScene(scene);
        check(rtcGetDeviceError(dev)==RTC_ERROR_NONE,"BVH build failed");
    }
    ~Tree(){rtcReleaseScene(scene);}
    bool cast(Vec start,Vec dir,float range,Vec& normal,RGBA& color) const{
        RTCRayHit q{};
        q.ray.org_x=start.x;q.ray.org_y=start.y;q.ray.org_z=start.z;
        q.ray.dir_x=dir.x;q.ray.dir_y=dir.y;q.ray.dir_z=dir.z;
        q.ray.tnear=.00001f;q.ray.tfar=range;q.ray.mask=~0u;q.hit.geomID=RTC_INVALID_GEOMETRY_ID;
        rtcIntersect1(scene,&q);
        if (q.hit.geomID==RTC_INVALID_GEOMETRY_ID)return false;
        auto &x=geo.at(q.hit.primID,0),&y=geo.at(q.hit.primID,1),&z=geo.at(q.hit.primID,2);
        float s=q.hit.u,t=q.hit.v,r=1-s-t;
        normal=(x.n*r+y.n*s+z.n*t).unit();
        color=x.c.color()*r+y.c.color()*s+z.c.color()*t;
        return true;
    }
};
struct Triangle {
    const Vtx &p,&q,&r;
    float a,b,c,d;
    int x0,x1,y0,y1;
    Triangle(const Shape& low,U i,int side):p(low.at(i,0)),q(low.at(i,1)),r(low.at(i,2)){
        float u=q.u-p.u, v=q.v-p.v, s=r.u-p.u, t=r.v-p.v;
        float det=u*t-v*s; a=t/det; b=-s/det; c=-v/det; d=u/det;
        x0=max(0,int(floorf(side*min({p.u,q.u,r.u})))); x1=min(side,int(ceilf(side*max({p.u,q.u,r.u}))));
        y0=max(0,int(floorf(side*min({p.v,q.v,r.v})))); y1=min(side,int(ceilf(side*max({p.v,q.v,r.v}))));
        if(fabsf(det)<1e-12f)x1=0;
    }
    bool sample(float u,float v,Vec& point,Vec& norm) const{
        float x=u-p.u,y=v-p.v;
        float s=x*a+y*b,t=x*c+y*d,r0=1-s-t;
        if(min({s,t,r0})<-.000001f)return false;
        point=p.p*r0+q.p*s+r.p*t;
        norm=(p.n*r0+q.n*s+r.n*t).unit();
        return true;
    }
};


struct Sample {Vec n;RGBA c; B m;};
static void bake(RTCDevice device,fs::path source,fs::path out,int side,int ss,float cageFactor){
    auto start=chrono::steady_clock::now();
    ifstream in(source,ios::binary);
    in.exceptions(ios::failbit|ios::badbit);
    check(read<U>(in)==0x454e4946,"unexpected format");
    Shape low(in),high(in);
    Image oldN(in),oldC(in);
    Tree tree(device,high);
    Image N(side,{255,128,128,255}),P(side,{128,128,128,0});
    float edge=max(low.edge(),high.edge());
    float extra=max({0.f,low.lo.x-high.lo.x,low.lo.y-high.lo.y,low.lo.z-high.lo.z,high.hi.x-low.hi.x,high.hi.y-low.hi.y,high.hi.z-low.hi.z});
    // Ignore isolated decorative outliers. A smaller secondary probe will
    // catch the nearer layer in corners, folds and shallow engravings.
    float cage=clamp(cageFactor*(.006f*edge+.65f*extra+.28f),edge*.0025f,edge*.066f);
    const int rows=16, tiles=(side+rows-1)/rows;
    vector<vector<U>> lists(tiles);
    vector<Triangle> faces;
    for(U i=0;i<low.ix.size()/3;++i){
        faces.emplace_back(low,i,side);auto& t=faces.back();
        if(t.x0>=t.x1||t.y0>=t.y1)continue;
        for(int k=t.y0/rows;k<=(t.y1-1)/rows;++k)lists[k].push_back(i);
    }
    vector<B> mask(size_t(side)*side);
    long long drawn=0,hit=0,sa=0;
    float corr[3][3]={};double sim=0,col=0;
    #pragma omp parallel for schedule(dynamic,1) reduction(+:drawn,hit,sa,sim,col)
    for(int k=0;k<tiles;++k){
        const int first=k*rows,last=min(side,first+rows);
        vector<Sample> buf(size_t(last-first)*side);
        float local[3][3]={};
        for(U i:lists[k]){
            auto& f=faces[i];
            for(int y=max(first,f.y0);y<min(last,f.y1);++y){
                for(int x=f.x0;x<f.x1;++x){
                    auto& px=buf[size_t(y-first)*side+x];
                    for(int j=0;j<ss;++j){
                        B bit=B(1<<j);if(px.m&bit)continue;
                        float u=(x+(ss==1?.5f:(j==0?.375f:j==1?.875f:j==2?.125f:.625f)))/side;
                        float v=(y+(ss==1?.5f:(j==0?.125f:j==1?.375f:j==2?.625f:.875f)))/side;
                        Vec p,n;
                        if(!f.sample(u,v,p,n))continue;
                        auto guide=oldN.at(u,v).norm();auto paint=oldC.at(u,v).color();
                        Vec winner=n;RGBA base=paint;
                        // Compare ray validity against the previous authored
                        // layer, keeping very fine features that point away.
                        auto valid=[&](Vec z){return .7f*z.dot(guide)+.3f*z.dot(n);};
                        bool ok=tree.cast(p+n*cage,n*(-1.f),cage*2.6f,winner,base);
                        if(!ok || valid(winner)<.4f || base.diff(paint)>210.f){
                            Vec alt;RGBA dye;
                            if(tree.cast(p+n*(cage*.18f),n*(-1.f),cage*2.6f,alt,dye)
                            && (!ok || valid(alt)-.0009f*dye.diff(paint)>valid(winner)-.0009f*base.diff(paint))){
                                winner=alt;base=dye;ok=true;
                            }
                        }
                        if(ok && valid(winner)<-.35f)ok=false;
                        if(!ok){
                            // Small intentional gaps and decimated protrusions
                            // retain the original paint and normals.
                            base=paint;winner=guide;
                        }
                        hit+=int(ok); ++sa;
                        px.c=px.c+base;px.n=px.n+winner;px.m|=bit;
                    }
                }
            }
        }
        for(int y=first;y<last;++y)for(int x=0;x<side;++x){
            size_t at=size_t(y)*side+x;
            auto& t=buf[size_t(y-first)*side+x];
            if(!t.m)continue;
            ++drawn; mask[at]=1;
            float inv=1.f/float(__popcnt(t.m));
            Vec z=t.n.unit();RGBA c=t.c*inv;
            N.p[at]=Pixel::from(z);P.p[at]=Pixel::from(c);
            Vec a=oldN.at((x+.5f)/side,(y+.5f)/side).norm();
            auto b=oldC.at((x+.5f)/side,(y+.5f)/side).color();
            float a0[]={a.x,a.y,a.z},z0[]={z.x,z.y,z.z};
            for(int q=0;q<3;++q)for(int r=0;r<3;++r)local[q][r]+=a0[q]*z0[r];
            sim+=a.dot(z);col+=c.diff(b)*.25;
        }
        #pragma omp critical
        { for(int q=0;q<3;++q)for(int r=0;r<3;++r)corr[q][r]+=local[q][r]; }
    }
    check(drawn>0,"no painted surface");
    // Dilate under the UV boundaries to prevent pale halos at a distance.
    // All reads come from the previous iteration, with deterministic tie breaks.
    vector<size_t> frontier,next;
    const int dirs[]={-side,side,-1,1};
    for(int y=0;y<side;++y)for(int x=0;x<side;++x){
        size_t offset=size_t(y)*side+x;
        if(!mask[offset])continue;
        for(int d:dirs){
            if((x==0 && d==-1) || (x==side-1 && d==1))continue;
            size_t k=offset+d;
            if(k<mask.size()&&!mask[k]){frontier.push_back(offset);break;}
        }
    }
    for(int layer=0;layer<16;++layer){
        next.clear();
        for(auto i:frontier){
            int x=int(i%side);
            for(int d:dirs){
                if((x==0&&d==-1)||(x==side-1&&d==1))continue;
                size_t k=i+d;if(k>=mask.size()||mask[k])continue;
                N.p[k]=N.p[i];P.p[k]=P.p[i];mask[k]=1;next.push_back(k);
            }
        }
        frontier.swap(next);
        if(frontier.empty())break;
    }
    string name=source.stem().string();
    fs::create_directories(out);
    N.write(out/("T_"+name+"_N.partial.png"),false);
    P.write(out/("T_"+name+"_P.partial.png"),true);
    for(char end:{'N','P'}){
        string prefix="T_"+name+"_"+end;
        fs::rename(out/(prefix+".partial.png"),out/(prefix+".png"));
    }
    double t=chrono::duration<double>(chrono::steady_clock::now()-start).count();
    cout<<"BAKE "<<name<<" "<<oldN.w<<" "<<oldC.w<<" "<<side<<" "<<ss<<" "<<low.ix.size()/3<<" "<<high.ix.size()/3
        <<" "<<fixed<<setprecision(5)<<double(drawn)/(side*side)<<" "<<double(hit)/sa<<" "<<sim/drawn<<" "<<col/drawn<<" "<<t;
    for(auto& line:corr)for(auto x:line)cout<<" "<<x/float(drawn);
    cout<<endl;
}
int main(int argc,char** argv){
    if(argc<7)return 2;
    if(FAILED(CoInitializeEx(nullptr,COINIT_MULTITHREADED)))return 3;
    auto device=rtcNewDevice("threads=4");
    if(!device)return 4;
    int threads=clamp(atoi(argv[6]),1,12);
    omp_set_num_threads(threads);
    int side=atoi(argv[4]),samples=atoi(argv[5]);
    if(side<256||side>4096||(samples!=1&&samples!=4))return 5;
    ifstream names(argv[1]);if(!names)return 6;
    int count=0,fail=0;
    for(string key;names>>key;){
        if(key.find_first_not_of("ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789_")!=string::npos)return 7;
        fs::path from=fs::path(argv[2])/(key+".finish"),out=argv[3];
        if(argc>=9 && string(argv[8])=="resume" && fs::exists(out/("T_"+key+"_N.png")) && fs::exists(out/("T_"+key+"_P.png")))continue;
        try{bake(device,from,out,side,samples,argc>=8?float(atof(argv[7])):1.f);++count;}
        catch(const exception& e){cerr<<"FAILED "<<key<<" "<<e.what()<<endl;++fail;}
    }
    rtcReleaseDevice(device);CoUninitialize();
    cout<<"DONE "<<count<<" failures "<<fail<<endl;
    return fail?1:0;
}
