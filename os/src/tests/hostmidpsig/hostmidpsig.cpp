// Copyright The Phorepoc Authors
// SPDX-License-Identifier: Apache-2.0

// hostmidpsig.cpp -- host test of JRT's check of a signed MIDlet suite (javacommons/security, with patches/ applied)
// over a native OpenSSL 3.5: the two source files are included as they are; what they call of the phone is not linked,
// but for the IMEI. Arguments: the directory of the certificates run.sh made.
#include <stdlib.h>
// (computeDigest1 is private)
#define private public
#include "securityutils.h"
#undef private
#include "midpauthenticationmoduleimpl.cpp"
#include "securityutils.cpp"

#include <fstream>
#include <iterator>
#include <sstream>

TelUtils* TelUtils::createInstance() { return new TelUtils; }
void TelUtils::getImei(std::string& imei) { imei = "123456789012345"; }

static std::string gDir;
static int gFailed = 0;

static std::string file(const std::string& name)
{
    std::ifstream f((gDir + "/" + name).c_str(), std::ios::binary);
    return std::string(std::istreambuf_iterator<char>(f), std::istreambuf_iterator<char>());
}

static std::string word(const std::string& name)
{
    std::istringstream s(file(name));
    std::string w;
    s >> w;
    return w;
}

static void check(const char* what, bool ok, const std::string& seen)
{
    printf("%s %s%s%s\n", ok ? "ok  " : "FAIL", what, ok ? "" : ": ", ok ? "" : seen.c_str());
    if (!ok) gFailed++;
}

struct Result
{
    int code;
    char jar[2*SHA_1_DIGEST_LEN + 1];
    char root[MD5_DIGEST_LEN + 1];
    CERT_DETAILS details;
};

// chain: names of .pem files, the signing certificate first; roots: names of .der files; sig: the signature's file
static Result verify(const std::string& chain, const std::string& roots, const std::string& sig)
{
    Result r;
    memset(&r, 0, sizeof(r));
    std::vector<std::string> pems;
    std::vector<char*> ptrs;
    std::istringstream c(chain), q(roots);
    std::string n;
    while (c >> n) pems.push_back(file(n + ".pem"));
    for (size_t i = 0; i < pems.size(); i++) ptrs.push_back(const_cast<char*>(pems[i].c_str()));
    std::vector<std::string> cas;
    while (q >> n) cas.push_back(file(n + ".der"));
    std::string s = file(sig);
    r.code = verifyCertChain(&ptrs[0], ptrs.size(), (const unsigned char*)s.data(), s.size(), cas, r.jar, r.root, &r.details);
    return r;
}

static void code(const char* what, const std::string& chain, const std::string& roots, const std::string& sig, int expected)
{
    Result r = verify(chain, roots, sig);
    std::ostringstream s;
    s << "result " << r.code << ", expected " << expected;
    check(what, r.code == expected, s.str());
}

int main(int, char** argv)
{
    gDir = argv[1];
    Result r = verify("leaf int", "root", "leaf.sig");
    std::ostringstream s;
    s << r.code;
    check("signed through an intermediate certificate", r.code == KCertAndSignatureOk, s.str());
    check("the digest in the signature", word("jar.sha1") == r.jar, r.jar);
    check("the hash that names the root", word("root.hash") == r.root, r.root);
    if (r.code == KCertAndSignatureOk)
    {
        check("serial number", word("leaf.serial") == r.details.serial_number, r.details.serial_number);
        check("fingerprint", word("leaf.sha1") == r.details.fingerprint, r.details.fingerprint);
        check("start of validity", word("leaf.start") == r.details.notBefore, r.details.notBefore);
        check("organization", std::string("Test Company") == r.details.organization, r.details.organization);
    }
    r = verify("direct", "root", "direct.sig");
    check("signed by the root itself, and its hash", r.code == KCertAndSignatureOk && word("root.hash") == r.root, r.root);
    code("a root that cannot be read is passed over", "leaf int", "broken root", "leaf.sig", KCertAndSignatureOk);
    code("expired", "expired int", "root", "expired.sig", KCertExpiredFailure);
    code("unknown root", "leaf int", "other", "leaf.sig", KMissingRoot);
    code("the signature of another key", "leaf int", "root", "direct.sig", KSignatureVerificationFailure);
    code("a damaged signature", "leaf int", "root", "damaged.sig", KSignatureVerificationFailure);
    code("not for signing code", "server int", "root", "server.sig", KUnknownExtendedKeyUsage);
    code("an elliptic-curve key", "ec int", "root", "ec.sig", KSignatureVerificationFailure);
    code("an unknown critical extension, the first one", "critical int", "root", "critical.sig", KCertValidationFailure);
    code("a developer certificate for this phone", "dev int", "root", "dev.sig", KCertAndSignatureOk);
    code("a developer certificate for another phone", "devother int", "root", "devother.sig", KCertValidationFailure);
    code("a developer certificate with an unknown critical extension", "devcrit int", "root", "devcrit.sig", KCertValidationFailure);

    char* digest = SecurityUtils::computeDigest1((gDir + "/jar").c_str());
    check("digest of a small file", digest && word("jar.sha1") == digest, digest ? digest : "none");
    digest = SecurityUtils::computeDigest1((gDir + "/big").c_str());
    check("digest of a file in pieces", digest && word("big.sha1") == digest, digest ? digest : "none");
    printf(gFailed ? "%d FAILED\n" : "all passed\n", gFailed);
    return gFailed != 0;
}
