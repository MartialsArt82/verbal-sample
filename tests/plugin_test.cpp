// MIT. Real ABI + display + DSP integration, using the exact plugin implementation.
#include <cassert>
#include <chrono>
#include <fstream>
#include <vector>
#include <filesystem>
#include "../src/plugin.cpp"
static intptr_t host(Vst2Effect*,int32_t op,int32_t,intptr_t,void*p,float){return op==37&&p&&!std::strcmp((char*)p,SAMPLE_SCREEN_VST2_CANDO)?1:0;}
static void param(Vst2Effect*e,int i,double x){e->set_parameter(e,i,normal(i,x));}
static double read_engine(Vst2Effect*e,const char*key){char b[80];assert(of(e).api->get_param(of(e).engine,key,b,sizeof b)>0);return std::atof(b);}
static double feed(Vst2Effect*e,int rate,double seconds,int style=0){
 e->dispatcher(e,10,0,0,nullptr,float(rate));
 double energy=0;uint64_t total=uint64_t(rate*seconds),at=0;int sizes[]={1,17,64,127,255,512};
 for(int block=0;at<total;block++){
  int n=int(std::min<uint64_t>(sizes[block%6],total-at));float l[512],r[512],a[512],b[512];
  for(int i=0;i<n;i++){double t=double(at+i)/rate;float x=style==1?0:.18f*float(std::sin(6.283185307179586*220*t));l[i]=r[i]=x;}
  float*in[]={l,r},*out[]={a,b};e->process_replacing(e,in,out,n);
  for(int i=0;i<n;i++){assert(std::isfinite(a[i])&&std::isfinite(b[i]));assert(std::fabs(a[i])<=.99);if(at>total/2)energy+=a[i]*a[i];}
  at+=n;
 }
 return energy;
}
static void screen_test(Vst2Effect*e){
 const auto*sc=reinterpret_cast<const sample_screen_t*>(e->dispatcher(e,50,SAMPLE_SCREEN_VST2,0,nullptr,0));assert(sc);
 uint32_t ids[3];sc->controls(e,ids);assert(ids[0]==SAMPLE_SCREEN_NO_CONTROL);
 sample_screen_input_t push{SAMPLE_SCREEN_PUSH,1,0},step{SAMPLE_SCREEN_STEP,1,0};
 assert(sc->input(e,&push));sc->controls(e,ids);assert(ids[0]==24&&ids[1]==1&&ids[2]==2);
 const int widths[]={240,320},heights[]={96,144,160,218,240};
 std::filesystem::create_directories("preview");
 for(int page=0;page<page_count;page++){
  if(page){sc->input(e,&step);sc->input(e,&push);} // Step goes to next page selector; Push opens it.
  sc->controls(e,ids);for(int k=0;k<3;k++)assert(ids[k]==uint32_t(pages[page].ids[k]));
  for(int w:widths)for(int h:heights){
   int stride=w+7;std::vector<uint32_t> px(size_t(stride*h)+16,0xdeadbeef);
   sample_screen_frame_t f{};f.pixels=px.data()+8;f.width=w;f.height=h;f.stride=stride;f.redraw_all=1;f.pots[0]=10;f.pots[1]=60;f.pots[2]=127;
   assert(sc->draw(e,&f));for(int i=0;i<8;i++){assert(px[i]==0xdeadbeef);assert(px[px.size()-1-i]==0xdeadbeef);}
   for(int y=0;y<h;y++)for(int x=w;x<stride;x++)assert(f.pixels[y*stride+x]==0xdeadbeef);
   f.redraw_all=0;assert(!sc->draw(e,&f));
   if(w==320&&h==218){std::ofstream out("preview/page-"+std::to_string(page+1)+".ppm",std::ios::binary);out<<"P6\n320 218\n255\n";for(int y=0;y<h;y++)for(int x=0;x<w;x++){uint32_t v=f.pixels[y*stride+x];char rgb[]={char(v>>16),char(v>>8),char(v)};out.write(rgb,3);}}
  }
 }
 sample_screen_input_t extreme{SAMPLE_SCREEN_WHEEL,INT32_MIN,0};sc->input(e,&extreme);assert(of(e).pending==0);extreme.value=INT32_MAX;sc->input(e,&extreme);assert(of(e).pending==page_count-1);
 std::puts("UI: every page, navigation, parameter IDs, compact/full layouts and guarded strides passed");
}
int main(){
 auto*e=VSTPluginMain(host);assert(e);e->dispatcher(e,0,0,0,nullptr,0);assert(e->unique_id==int(uid));assert(e->params==31&&e->inputs==2&&e->outputs==2);
 e->set_parameter(e,24,NAN);assert(e->get_parameter(e,24)==normal(24,0));
 for(int i=0;i<parameter_count;i++){e->set_parameter(e,i,2);assert(e->get_parameter(e,i)<=1);e->set_parameter(e,i,-1);assert(e->get_parameter(e,i)>=0);}
 e->dispatcher(e,1,0,0,nullptr,0);e=VSTPluginMain(host);e->dispatcher(e,0,0,0,nullptr,0);
 for(int rate:{44100,48000,96000}){
  double en=feed(e,rate,1);double hz=read_engine(e,"detected_hz");std::printf("%d Hz host: detected %.3f Hz, energy %.3f\n",rate,hz,en);assert(std::fabs(1200*std::log2(hz/220))<20&&en>1);
 }
 param(e,5,2);float l[256]{},r[256]{},a[256],b[256];float*in[]={l,r},*out[]={a,b};e->process_replacing(e,in,out,256);assert(read_engine(e,"key")==0&&actual(16,e->get_parameter(e,16))==0);
 param(e,16,25);param(e,4,0);param(e,27,6);param(e,28,-1);param(e,29,17);param(e,30,.7);
 void*ptr=nullptr;intptr_t len=e->dispatcher(e,23,0,0,&ptr,0);std::vector<unsigned char>saved((unsigned char*)ptr,(unsigned char*)ptr+len);
 param(e,30,0);assert(e->dispatcher(e,24,0,len,saved.data(),0)==1);e->process_replacing(e,in,out,256);assert(std::fabs(read_engine(e,"osc2_level")-.7)<1e-5);assert(read_engine(e,"mode")==0);
 assert(e->dispatcher(e,24,0,len-1,saved.data(),0)==0);saved[0]^=1;assert(e->dispatcher(e,24,0,len,saved.data(),0)==0);
 e->dispatcher(e,1,0,0,nullptr,0);
 // The second oscillator must actually affect audio, and must be saved independently per instance.
 auto*x=VSTPluginMain(host);auto*y=VSTPluginMain(host);param(y,30,1);param(y,28,1);
 double en1=feed(x,48000,1),en2=feed(y,48000,1);assert(std::fabs(en1-en2)>.1);
 assert(actual(30,x->get_parameter(x,30))==0);assert(feed(y,48000,2,1)<1e-8);
 screen_test(x);x->dispatcher(x,1,0,0,nullptr,0);y->dispatcher(y,1,0,0,nullptr,0);
 std::puts("DSP/state: rates, pitch, output limits, Osc2, silent release, independent instances and invalid chunks passed");
}
