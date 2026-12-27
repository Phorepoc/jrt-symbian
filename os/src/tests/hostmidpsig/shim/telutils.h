// Copyright The Phorepoc Authors
// SPDX-License-Identifier: Apache-2.0

// telutils.h -- host stand-in for JRT's class over the telephony server
#ifndef TELUTILS_H
#define TELUTILS_H

#include <string>

namespace java
{
namespace security
{

class TelUtils
{
public:
    static TelUtils* createInstance();
    void getNetworkCodes(std::string& mnc, std::string& mcc);
    void getImei(std::string& imei);
};

} // end namespace security
} // end namespace java

#endif // TELUTILS_H
