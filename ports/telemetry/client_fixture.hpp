#pragma once
// Standalone recorder tests share the real simulation and a local-only, deterministic transport.
#include "../../src/renderer.hpp"
#include "../../src/simulation.hpp"
#include "../../src/save.hpp"
#include "../../src/profile.hpp"
#include <cassert>
#include <fstream>
enum class Screen{Title,Play,Paused,Upgrade,Promotion,Over,Victory,Puzzle,Rooms,Multiplayer};
static bool sandboxRun=false;
static int onlineSeat=-1;
#include "../../src/balance_client.hpp"
static unsigned nonce=0,posts=0,cancels=0;
static int status=-1;
static bool storeBalanceConsent(bool){return true;}
static std::string balancePlayerId(){return "0123456789abcdef0123456789abcdef";}
static void balanceNonce(uint32_t* out){out[0]=++nonce;}
static bool sendBalanceBatch(const std::string& data){assert(data.size()<=32768);++posts;return true;}
static int pollBalancePost(){return status;}
static void cancelBalancePost(){++cancels;}
