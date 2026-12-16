#pragma once
// The v34 unlock record had only the two classic fields.
static Bytes captureV34(){
 auto bytes=captureRun();
 bytes.resize(bytes.size()-sizeof(NightShift)-sizeof(Mastery)-sizeof(Consequences)-sizeof(FieldState));
 const auto end=bytes.end()-sizeof(BattleDamage)-3;
 bytes.erase(end-sizeof(uint32_t),end);
 RunSave header;std::memcpy(&header,bytes.data(),sizeof header);
 header.version=34;header.bytes=bytes.size();header.checksum=digest(bytes);
 std::memcpy(bytes.data(),&header,sizeof header);return bytes;
}
// Rebuild the shorter rank block used by versions 23 through 27 before
// individual migration tests trim later extensions or modify the header.
static Bytes captureV27(){
 auto bytes=captureV34();
 RunSave header;
 std::memcpy(&header,bytes.data(),sizeof header);
 const auto offset=sizeof header+header.lootCount*sizeof(Drop)+header.tileCount*sizeof(Dungeon::Cell)+sizeof(RunExtras)+sizeof(MintState);
 bytes.erase(bytes.begin()+offset+v27RankBytes,bytes.begin()+offset+sizeof(RankExtension)+sizeof(PassState)+sizeof(MiracleState));
 header.version=27;header.bytes=bytes.size();header.checksum=digest(bytes);
 std::memcpy(bytes.data(),&header,sizeof header);
 return bytes;
}
