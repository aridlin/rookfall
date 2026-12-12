#pragma once
// Rebuild the shorter rank block used by versions 23 through 27 before
// individual migration tests trim later extensions or modify the header.
static Bytes captureV27(){
 auto bytes=captureRun();
 RunSave header;
 std::memcpy(&header,bytes.data(),sizeof header);
 const auto offset=sizeof header+header.lootCount*sizeof(Drop)+header.tileCount*sizeof(Dungeon::Cell)+sizeof(RunExtras)+sizeof(MintState);
 bytes.erase(bytes.begin()+offset+v27RankBytes,bytes.begin()+offset+sizeof(RankExtension)+sizeof(PassState)+sizeof(MiracleState));
 header.version=27;header.bytes=bytes.size();header.checksum=digest(bytes);
 std::memcpy(bytes.data(),&header,sizeof header);
 return bytes;
}
