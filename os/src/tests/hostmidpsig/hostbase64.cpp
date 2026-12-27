// Copyright The Phorepoc Authors
// SPDX-License-Identifier: Apache-2.0

// hostbase64.cpp -- host test of the Base64 helpers of JRT's javautils (javacommonutils.cpp, with patches/ applied)
#include <stdio.h>
#include "javacommonutils.cpp"

static int gFailed = 0;

static void same(const char* what, const std::string& seen, const std::string& expected)
{
    bool ok = seen == expected;
    printf("%s base64: %s%s%s\n", ok ? "ok  " : "FAIL", what, ok ? "" : ": ", ok ? "" : seen.c_str());
    if (!ok) gFailed++;
}

int main()
{
    // the test vectors of RFC 4648
    const char* plain[] = { "", "f", "fo", "foo", "foob", "fooba", "foobar" };
    const char* coded[] = { "", "Zg==", "Zm8=", "Zm9v", "Zm9vYg==", "Zm9vYmE=", "Zm9vYmFy" };
    for (int i = 0; i < 7; i++)
    {
        same("encode", JavaCommonUtils::base64encode(plain[i]), coded[i]);
        same("decode", JavaCommonUtils::base64decode(coded[i]), plain[i]);
    }
    std::string all;
    for (int i = 0; i < 256; i++) all += (char)i;
    for (int cut = 0; cut < 3; cut++)
    {
        std::string part = all.substr(0, 256 - cut);
        same("every byte", JavaCommonUtils::base64decode(JavaCommonUtils::base64encode(part)), part);
    }
    same("line ends", JavaCommonUtils::base64decode("Zm9v\r\nYmFy\n"), "foobar");
    same("a strange character", JavaCommonUtils::base64decode("Zm9*"), "");
    same("cut off", JavaCommonUtils::base64decode("Zm9vYg="), "");
    same("one character left", JavaCommonUtils::base64decode("Zm9vY"), "");
    same("text after the end", JavaCommonUtils::base64decode("Zg==Zg=="), "");
    printf(gFailed ? "%d FAILED\n" : "all passed\n", gFailed);
    return gFailed != 0;
}
