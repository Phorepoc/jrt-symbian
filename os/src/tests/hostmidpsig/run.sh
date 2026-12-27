#!/usr/bin/env bash
# Copyright The Phorepoc Authors
# SPDX-License-Identifier: Apache-2.0

# run.sh -- the host test of JRT's check of signed MIDlet suites and of its Base64 helpers, in the toolchain container
# (g++, the openssl command), after recipes/prepare.sh. OPENSSL_HOST is a native build of OpenSSL with the options of the
# device (libcrypto.a, include/), OPENSSL_SRC its source: the tls layer's os/src/tests/hostlibssl/run.sh makes both.
# The certificates are test data, made fresh on every run.
set -euo pipefail
: "${PHOREPOC_BUILD:?}" "${OPENSSL_HOST:?}" "${OPENSSL_SRC:?}"
here=$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)
J=$PHOREPOC_BUILD/jrt/oss.FCL.sf.app.JRT
S=$J/javacommons/security
W=$(mktemp -d); trap 'rm -rf "$W"' EXIT

CXX="g++ -std=gnu++03 -fpermissive -w -O1 -g -fsanitize=address -fno-pie -no-pie -Wl,--unresolved-symbols=ignore-all"
INC="-I$here/shim -I$S/src -I$S/src/utils -I$S/src.s60 -I$S/inc -I$S/build/phorepoc_gen -I$J/inc -I$J/javacommons/inc \
	-I$J/javacommons/utils/inc -I$PHOREPOC_BUILD/jrt/epoc32/include"
$CXX -I"$OPENSSL_HOST/include" -I"$OPENSSL_SRC/include" $INC "$here/hostmidpsig.cpp" "$OPENSSL_HOST/libcrypto.a" -o "$W/midpsig"
$CXX $INC -I$J/javacommons/utils/src "$here/hostbase64.cpp" -o "$W/base64"

C=$W/c; mkdir "$C"; cd "$C"
IMEI="DER:30:82:00:11:0C:0F"
cat > x.cnf <<EOF
[ca]
basicConstraints = critical,CA:TRUE
[leaf]
extendedKeyUsage = codeSigning
[server]
extendedKeyUsage = serverAuth
[critical]
1.2.3.4.5 = critical,DER:05:00
[dev]
1.3.6.1.4.1.94.1.49.1.2.2.7 = critical,$IMEI:31:32:33:34:35:36:37:38:39:30:31:32:33:34:35
[devother]
1.3.6.1.4.1.94.1.49.1.2.2.7 = critical,$IMEI:39:39:39:39:39:39:39:39:39:39:39:39:39:39:39
[devcrit]
1.3.6.1.4.1.94.1.49.1.2.2.7 = critical,$IMEI:31:32:33:34:35:36:37:38:39:30:31:32:33:34:35
1.2.3.4.5 = critical,DER:05:00
EOF
serial=0x5A0102030405060708090A
# cert NAME ISSUER SECTION [KEY OPTIONS ...]: ISSUER "self" = a root
cert() {
	local n=$1 by=$2 ext=$3; shift 3
	openssl genpkey ${KEY:--algorithm RSA -pkeyopt rsa_keygen_bits:2048} -out $n.key 2>/dev/null
	openssl req -new -key $n.key -subj "/CN=Test $n/O=Test Company" -out $n.csr
	if [ $by = self ]; then openssl x509 -req -in $n.csr -signkey $n.key -sha1 -days 3650 -extfile x.cnf -extensions $ext -out $n.pem 2>/dev/null
	else openssl x509 -req -in $n.csr -CA $by.pem -CAkey $by.key -set_serial $serial -sha1 -days ${DAYS:-365} -extfile x.cnf -extensions $ext -out $n.pem 2>/dev/null; fi
}
head -c 5000 /dev/urandom > jar; head -c 300000 /dev/urandom > big
for f in jar big; do sha1sum $f | cut -d' ' -f1 | tr a-f A-F > $f.sha1; done
cert root self ca; cert other self ca; cert int root ca
cert leaf int leaf; cert direct root leaf; cert server int server; cert critical int critical
cert dev int dev; cert devother int devother; cert devcrit int devcrit
DAYS=-1 cert expired int leaf
KEY="-algorithm EC -pkeyopt ec_paramgen_curve:P-256" cert ec int leaf
for n in root other; do openssl x509 -in $n.pem -outform DER -out $n.der; done
echo "not a certificate" > broken.der
for n in leaf direct server critical dev devother devcrit expired ec; do openssl dgst -sha1 -sign $n.key -out $n.sig jar; done
head -c 255 leaf.sig > damaged.sig; printf 'x' >> damaged.sig
openssl x509 -in root.pem -noout -subject_hash_old | tr a-f A-F > root.hash
echo ${serial#0x} > leaf.serial
openssl x509 -in leaf.pem -noout -fingerprint -sha1 | sed 's/.*=//; s/://g' > leaf.sha1
date -u -d "$(openssl x509 -in leaf.pem -noout -startdate | cut -d= -f2)" +%Y%m%d%H%M%S > leaf.start

export ASAN_OPTIONS=detect_leaks=0
"$W/base64"
"$W/midpsig" "$C"
