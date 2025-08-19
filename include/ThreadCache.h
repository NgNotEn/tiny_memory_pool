#ifndef _THREADCACHE_H_
#define _THREADCACHE_H_
#include "FixedSizeMp.hpp"
class TheadCache: public FixedSizeMp{};
static thread_local TheadCache tls_cache;// 线程独享实例
#endif