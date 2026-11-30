/*
 * Copyright (C) 2026 The LineageOS Project
 *
 * SPDX-License-Identifier: Apache-2.0
 */

#pragma once

#include <initializer_list>

#include <log/log.h>

/*
 * The part of the MediaTek IMetadata interface (libmtkcam_metadata.so) that
 * the static metadata functions use. Only the exported member functions are
 * called, so the classes declare no layout beyond the size of IEntry: the
 * Realme R halsensor keeps an IEntry in 0x40 bytes of stack and the
 * IEntry(unsigned int) constructor writes no further than offset 0x40.
 */
namespace NSCam {

template <typename T>
struct Type2Type {};

struct MPoint {
    int x;
    int y;
};

struct MSize {
    int w;
    int h;
};

struct MRect {
    MPoint p;
    MSize s;
};

struct MRational {
    int numerator;
    int denominator;
};

class IMetadata {
  public:
    class IEntry {
      public:
        explicit IEntry(unsigned int tag);
        ~IEntry();

        void push_back(const unsigned char& item, Type2Type<unsigned char>);
        void push_back(const int& item, Type2Type<int>);
        void push_back(const long& item, Type2Type<long>);
        void push_back(const float& item, Type2Type<float>);
        void push_back(const MSize& item, Type2Type<MSize>);
        void push_back(const MRect& item, Type2Type<MRect>);
        void push_back(const MRational& item, Type2Type<MRational>);

      private:
        IEntry(const IEntry&) = delete;
        IEntry& operator=(const IEntry&) = delete;

        alignas(16) unsigned char mStorage[0x40];
    };

    int update(unsigned int tag, const IEntry& entry);

  private:
    IMetadata() = delete;
};

static_assert(sizeof(MSize) == 8 && sizeof(MRect) == 16 && sizeof(MRational) == 8);

}  // namespace NSCam

namespace cereus::camcust {

// One IMetadata entry with the given values; false (after a log line) when
// IMetadata::update() refuses it, as the original functions do.
template <typename T>
bool addEntry(NSCam::IMetadata& meta, unsigned int tag, std::initializer_list<T> values) {
    NSCam::IMetadata::IEntry entry(tag);
    for (const T& value : values) entry.push_back(value, NSCam::Type2Type<T>());
    int err = meta.update(tag, entry);
    if (err != 0) {
        __android_log_print(ANDROID_LOG_ERROR, "camcust_cereus",
                            "IMetadata::update() of tag 0x%x failed: %d", tag, err);
        return false;
    }
    return true;
}

}  // namespace cereus::camcust
