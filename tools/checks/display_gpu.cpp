// Actual SDL GPU / Metal shaders and target recreation. Synthetic data only.
#include "../../src/gpu/r3d_gpu.h"
#include "../../src/host/display_color.h"
#include "../../src/host/crt_colour_params.h"
#include <string>
#include <string_view>
#include <cassert>
#include <cstdio>
#include <cmath>
static uint32_t pixel(SDL_Renderer *r,int x,int y){
 auto *a=SDL_RenderReadPixels(r,nullptr);assert(a);
 auto *b=SDL_ConvertSurface(a,SDL_PIXELFORMAT_ARGB8888);assert(b);
 uint32_t v=*reinterpret_cast<uint32_t*>(static_cast<uint8_t*>(b->pixels)+y*b->pitch+4*x);
 SDL_DestroySurface(a);SDL_DestroySurface(b);return v&0xffffff;
}
int main(){
 if(!SDL_Init(SDL_INIT_VIDEO)){
  std::fprintf(stderr,"FAIL: SDL_Init(SDL_INIT_VIDEO): %s\n",SDL_GetError());return 1;
 }
 if(!SDL_SetHint(SDL_HINT_GPU_DRIVER,"metal")){
  std::fprintf(stderr,"FAIL: could not select SDL Metal driver (priority overridden)\n");return 1;
 }
 auto *w=SDL_CreateWindow("ROM-free Model 3 GPU check",320,240,SDL_WINDOW_HIDDEN);
 if(!w){std::fprintf(stderr,"FAIL: SDL_CreateWindow (%s): %s\n",SDL_GetCurrentVideoDriver(),SDL_GetError());return 1;}
 auto *r=SDL_CreateRenderer(w,"gpu");
 if(!r){
  const std::string error=SDL_GetError(); // capture before diagnostics can overwrite SDL's thread-local error
  auto *probe=SDL_CreateGPUDevice(SDL_GPU_SHADERFORMAT_MSL,false,"metal");
  if(probe){
   std::fprintf(stderr,"FAIL: SDL GPU renderer (%s): %s; standalone Metal GPU device succeeded\n",SDL_GetCurrentVideoDriver(),error.c_str());
   SDL_DestroyGPUDevice(probe);
  }else std::fprintf(stderr,"FAIL: SDL GPU renderer (%s): %s; standalone Metal GPU device also failed: %s\n",SDL_GetCurrentVideoDriver(),error.c_str(),SDL_GetError());
  SDL_DestroyWindow(w);SDL_Quit();return 1;
 }
 auto *device=SDL_GetGPURendererDevice(r);
 const char *driver=device ? SDL_GetGPUDeviceDriver(device) : nullptr;
 if(!driver || std::string_view(driver)!="metal"){
  std::fprintf(stderr,"FAIL: SDL renderer did not expose the selected Metal GPU device\n");return 1;
 }
 R3dGpu gpu;
 if(!gpu.init(device)){std::fprintf(stderr,"FAIL: Real3D Metal pipeline: %s\n",gpu.error().c_str());return 1;}
 auto *crt=colour_shader(device);
 if(!crt){std::fprintf(stderr,"FAIL: CRT Metal shader: %s\n",SDL_GetError());return 1;}
 SDL_GPURenderStateCreateInfo config{};
 config.fragment_shader=crt;
 auto *colour_state=SDL_CreateGPURenderState(r,&config);
 if(!colour_state){std::fprintf(stderr,"FAIL: CRT renderer state: %s\n",SDL_GetError());return 1;}
 video::Scene scene;video::Viewport vp;vp.full_screen=true;
 vp.left=-1;vp.right=1;vp.bottom=-0.75f;vp.top=0.75f;vp.cota=1;
 video::Mesh mesh;
 const float quad[6][2]={{-20,-20},{20,-20},{20,20},{-20,-20},{20,20},{-20,20}};
 for(auto &p:quad){video::Vertex v{};v.pos[0]=p[0];v.pos[1]=p[1];v.pos[2]=-10;
  v.normal[2]=v.face_normal[2]=1;for(auto &c:v.colour)c=255;mesh.verts.push_back(v);}
 video::Model model;model.meshes=std::make_shared<std::vector<video::Mesh>>(1,mesh);
 model.matrix=video::Mat4::identity();vp.models.push_back(model);scene.viewports.push_back(vp);
 video::Raster prep;std::vector<uint16_t> tex(2048*2048);
 std::vector<m3::Model3::TexUpload> uploads;
 for(auto size:{std::pair{128,96},std::pair{2868,1320},std::pair{128,96}}){
  prep.resize(size.first,size.second);prep.prepare(scene);
  assert(gpu.output(size.first,size.second));assert(gpu.render(scene,prep,tex,uploads));
  std::vector<uint32_t> pixels;assert(gpu.read_output(pixels));
  assert(pixels.size()==size_t(size.first)*size.second);
  size_t drawn=0;for(auto v:pixels)drawn+=(v&0xffffff)!=0;assert(drawn>pixels.size()/2);
  prep.render(scene,tex.data());std::vector<uint32_t> ref(pixels.size());
  prep.to_premultiplied(reinterpret_cast<uint8_t*>(ref.data()),size.first*4);
  const size_t center=size_t(size.second/2)*size.first+size.first/2;
  assert(pixels[center]==ref[center]);prep.drop_buffers();
 }
 auto *t=SDL_CreateTexture(r,SDL_PIXELFORMAT_ARGB8888,SDL_TEXTUREACCESS_STATIC,4,4);assert(t);
 uint32_t pixels[16];for(auto &v:pixels)v=0xff404040;assert(SDL_UpdateTexture(t,nullptr,pixels,16));
 for(int gain:{100,150,200,100}){assert(prepare_overlay_view(r));assert(draw_game_picture(r,t,gain));unsigned c=64*gain/100;assert(pixel(r,160,120)==c*0x010101);}
 // Exercise the actual post-processing path used by the app, not only texture tint.
 constexpr float identity[9]={1,0,0,0,1,0,0,0,1};
 for(auto params:{std::pair{100,100},std::pair{125,100},std::pair{100,150},std::pair{100,50}}){
  const auto u=crt_colour::uniforms(identity,0,params.first,params.second);
  assert(prepare_overlay_view(r));
  assert(SDL_SetGPURenderStateFragmentUniforms(colour_state,0,u.data(),sizeof(float)*u.size()));
  assert(SDL_SetGPURenderState(r,colour_state));
  assert(SDL_RenderTexture(r,t,nullptr,nullptr));
  assert(SDL_SetGPURenderState(r,nullptr));
  const uint32_t actual=pixel(r,160,120);
  const double gray=64.0/255.0;
  const double lin=u[3]>0 ? std::pow(gray,u[3]) : std::pow((gray+0.055)/1.055,2.4);
  const double k=u[0]*lin;
  const int expected=int(std::lround((k<=0.0031308 ? k*12.92 : 1.055*std::pow(k,1/2.4)-0.055)*255));
  for(int shift:{0,8,16})assert(std::abs(int((actual>>shift)&255)-expected)<=2);
 }
 SDL_DestroyGPURenderState(colour_state);
 SDL_ReleaseGPUShader(device,crt);
 for(float aspect:{4.0f/3,16.0f/10,16.0f/9,64.0f/27}){
  assert(prepare_game_view(r,int(384*aspect),384));SDL_FRect area{};
  assert(SDL_GetRenderLogicalPresentationRect(r,&area));assert(std::abs(area.w/area.h-aspect)<0.004f);
 }
 SDL_DestroyTexture(t);gpu.shutdown();SDL_DestroyRenderer(r);SDL_DestroyWindow(w);SDL_Quit();
 puts("PASS: Model 3 synthetic geometry matches CPU center, Metal/CRT shaders, native target recreation, brightness and all fixed aspect presentations");
}
