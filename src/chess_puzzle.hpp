#pragma once
#include <array>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <vector>

namespace chessPuzzle {
enum Piece { Pawn=1, Knight, Bishop, Rook, Queen, King };
struct Move { int from=-1,to=-1; };
using Position=std::array<int8_t,64>;
struct Puzzle { const char* position; int moves; };

static Position readPosition(const char* fen){
 Position board{};
 int square=0;
 for(;*fen;fen++){
  char c=*fen;
  if(c=='/')continue;
  if(c>='1'&&c<='8'){square+=c-'0';continue;}
  bool white=c>='A'&&c<='Z';
  constexpr char symbols[]="pnbrqk";
  const char* piece=std::strchr(symbols,white?c-'A'+'a':c);
  if(piece&&square<64)board[square++]=static_cast<int8_t>((piece-symbols+1)*(white?1:-1));
 }
 return board;
}

static bool reaches(const Position& board,int from,int to,bool attack){
 if(from==to)return false;
 int dx=to%8-from%8,dy=to/8-from/8;
 int x=std::abs(dx),y=std::abs(dy),piece=std::abs(int(board[from]));
 switch(piece){
 case Pawn:{
  int forward=board[from]>0?-1:1;
  if(attack||board[to])return x==1&&dy==forward;
  if(dx||dy*forward<1||dy*forward>2)return false;
  return y==1||(from/8==(forward<0?6:1)&&!board[from+8*forward]);
 }
 case Knight:return x*y==2;
 case King:return x<=1&&y<=1;
 case Bishop:if(x!=y)return false;break;
 case Rook:if(dx&&dy)return false;break;
 case Queen:if(dx&&dy&&x!=y)return false;break;
 default:return false;
 }
 int step=(dx>0)-(dx<0)+8*((dy>0)-(dy<0));
 for(int square=from+step;square!=to;square+=step)if(board[square])return false;
 return true;
}

static bool inCheck(const Position& board,int side){
 int king=0;
 while(king<64&&board[king]!=side*King)king++;
 if(king==64)return true;
 for(int from=0;from<64;from++)
  if(board[from]*side<0&&reaches(board,from,king,true))return true;
 return false;
}
static Position play(Position board,Move move){
 int piece=board[move.from];
 // The authored positions have no castling rights, en passant or underpromotion.
 if(std::abs(piece)==Pawn&&move.to/8==(piece>0?0:7))piece=piece>0?Queen:-Queen;
 board[move.to]=static_cast<int8_t>(piece);
 board[move.from]=0;
 return board;
}
static bool legal(const Position& board,Move move,int side){
 return move.from>=0&&move.from<64&&move.to>=0&&move.to<64
  &&board[move.from]*side>0&&board[move.to]*side<=0&&std::abs(int(board[move.to]))!=King
  &&reaches(board,move.from,move.to,false)&&!inCheck(play(board,move),side);
}
static std::vector<Move> moves(const Position& board,int side){
 std::vector<Move> result;
 for(int from=0;from<64;from++)if(board[from]*side>0)
  for(int to=0;to<64;to++)if(legal(board,{from,to},side))result.push_back({from,to});
 return result;
}

static Move solution(const Position& board,int remaining);
static bool winsAfter(const Position& board,int remaining){
 auto replies=moves(board,-1);
 if(replies.empty())return inCheck(board,-1);
 if(remaining<=1)return false;
 for(Move reply:replies)if(solution(play(board,reply),remaining-1).from<0)return false;
 return true;
}
static Move solution(const Position& board,int remaining){
 if(remaining<=0)return {};
 for(Move move:moves(board,1))if(winsAfter(play(board,move),remaining))return move;
 return {};
}
struct Defense { Move move{}; bool refutes=true; };
static Defense defense(const Position& board,int remaining){
 Defense best{};
 int priority=-1;
 for(Move move:moves(board,-1)){
  Position after=play(board,move);
  const bool refutes=solution(after,remaining).from<0;
  // Demonstrate a refutation if Black has one. Otherwise every legal
  // reply permits mate, regardless of which opening White chose.
  const int score=(refutes?20:0)+std::abs(int(board[move.to]));
  if(score>priority){best={move,refutes};priority=score;}
 }
 return best;
}
}
