#pragma once
// A solved puzzle can override the look for this run, never the device opt-in.
static bool barePiecesActive(){return barePiecesMode&&(!night.mateSolved||night.bare);}
// The high bit of the sprite material enables an overlay without replacing
// the underlying finish, actor, or damage stage.
static constexpr int briefsFlag=128;
static int runPieceMaterial(int ink){return barePiecesActive()?ink|briefsFlag:ink;}
