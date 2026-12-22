#include "TopologyV4Plan.h"
#include "TopologyV4Windows.h"
#include <cassert>
#include <iostream>
int main() {
 std::vector<topologyv4::Display> original, target;
 assert(topologyv4::enumerateWindows(original));
 const topologyv4::Display* primary=nullptr;
 for(const auto& item:original) if(item.primary) { assert(!primary); primary=&item; }
 assert(primary);
 assert(topologyv4::makeGamingPlan(original,primary->mode,target));
 assert(topologyv4::topologyExactlyMatches(original,target));
 std::cout << "Read-only V4 enumeration and unchanged layout verified; displays=" << original.size() << "\n";
}
