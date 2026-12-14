// Independent native capability check for the macOS CI host, not the iOS target.
#import <Foundation/Foundation.h>
#import <Metal/Metal.h>
#include <cstdio>
int main()
{
 @autoreleasepool {
  id<MTLDevice> gpu=MTLCreateSystemDefaultDevice();
  NSArray<id<MTLDevice>> *devices=MTLCopyAllDevices();
  if(!gpu && devices.count==0) {
   std::puts("UNVERIFIED: Apple Metal reports no usable host device (native default=nil, enumeration=0).");
   return 77;
  }
  std::printf("Metal native device present (default=%s; enumeration=%lu)\n",gpu ? "yes" : "no",static_cast<unsigned long>(devices.count));
  return 0;
 }
}
