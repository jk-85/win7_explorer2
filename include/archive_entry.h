#ifndef EXPLORER2_ARCHIVE_ENTRY_H
#define EXPLORER2_ARCHIVE_ENTRY_H
/* Optional display metadata is independent of the validated path/size manifest.
   Blank values are unknown, not zero. Block IDs prevent attributing a solid
   compression block's entire packed size to the first file in that block. */
typedef struct {
    unsigned long long packed,block;
    BOOL packed_known,block_known;
    WCHAR modified[20],created[20],accessed[20],attributes[64];
} ArcMetadata;
typedef struct ArcEntry ArcEntry;
struct ArcEntry{ArcEntry *next;LPWSTR path;unsigned long long size;BOOL directory,synthetic,encrypted,special;ArcMetadata meta;};
#endif
