// Host-side parser test. Rendering and PS2 SDK dependencies are replaced by stubs.
#include "pch.h"
#include "partman.h"
#include "GroupData.h"
#include "gdrv.h"
#include "zdrv.h"

GroupData::GroupData(int id) : GroupId(id) {}
void GroupData::AddEntry(EntryData* entry) { Entries.push_back(entry); }
void DatFile::Finalize() {}
DatFile::~DatFile() {
    for (auto group : Groups) {
        for (auto entry : group->GetEntries()) delete entry;
        delete group;
    }
}
EntryData::~EntryData() {
    if (EntryType == FieldTypes::Bitmap16bit) delete reinterpret_cast<zmap_header_type*>(Buffer);
    else delete[] Buffer;
}
gdrv_bitmap8::gdrv_bitmap8(const dat8BitBmpHeader&) : IndexedBmpPtr(nullptr) {}
zmap_header_type::zmap_header_type(int w, int h, int s)
    : Width(w), Height(h), Stride(s), origStride(s), Resolution(0), ZPtr1(new uint16_t[s * h]) {}
zmap_header_type::~zmap_header_type() { delete[] ZPtr1; }

template<class T> void write(FILE* f, const T& v) { assert(fwrite(&v, sizeof v, 1, f) == 1); }

void test(const char* path, bool fullTilt, uint8_t resolution, bool mismatch) {
    FILE* f = fopen(path, "wb");
    assert(f);
    datFileHeader header{};
    strcpy(header.FileSignature, "PARTOUT(4.0)RESOURCE");
    header.NumberOfGroups = 1;
    write(f, header);
    write(f, uint8_t(2)); // depth map, followed by a short to test stream position
    write(f, uint8_t(FieldTypes::Bitmap16bit));
    write(f, uint32_t(sizeof(dat16BitBmpHeader) + 2 + (fullTilt ? 1 : 0)));
    if (fullTilt) write(f, resolution);
    dat16BitBmpHeader z{};
    z.Width = 1; z.Height = 1; z.Stride = mismatch ? 2 : 1;
    write(f, z);
    write(f, uint16_t(0x1234));
    write(f, uint8_t(FieldTypes::ShortValue));
    write(f, uint16_t(0x5678));
    fclose(f);

    DatFile* dat = partman::load_records(path, fullTilt);
    assert(dat && dat->Groups.size() == 1);
    auto group = dat->Groups[0];
    assert(group->EntryCount() == 2);
    auto map = reinterpret_cast<zmap_header_type*>(group->GetEntry(0)->Buffer);
    if (mismatch) assert(map->Width == 0 && map->Height == 0 && map->Stride == 0);
    else {
        assert(map->Resolution == (resolution == 255 || !fullTilt ? 0u : resolution));
        assert(map->Width == 1 && map->Height == 1 && map->ZPtr1[0] == 0x1234);
    }
    uint16_t trailing;
    memcpy(&trailing, group->GetEntry(1)->Buffer, sizeof trailing);
    assert(trailing == 0x5678);
    delete dat;
}
int main(int argc, char** argv) {
    assert(argc == 2);
    for (uint8_t r : {uint8_t(0), uint8_t(1), uint8_t(2), uint8_t(255)}) test(argv[1], true, r, false);
    test(argv[1], true, 1, true);
    test(argv[1], false, 0, false);
    test(argv[1], false, 0, true);
    puts("partman parser tests passed");
}
