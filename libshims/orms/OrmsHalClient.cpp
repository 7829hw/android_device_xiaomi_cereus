/*
 * Copyright (C) 2026 The LineageOS Project
 *
 * SPDX-License-Identifier: Apache-2.0
 */

#include <string>

namespace android {

// The Realme libmtkcam_featurepolicy imports only getInstance() from the
// Oplus ORMS (resource manager) client and null-checks the result at both
// call sites, so a null client turns the scene hints into no-ops.
class OrmsHalClient {
  public:
    static OrmsHalClient* getInstance(const std::string& name);
};

OrmsHalClient* OrmsHalClient::getInstance(const std::string& /*name*/) {
    return nullptr;
}

}  // namespace android
