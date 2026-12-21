# ICU, the second opinion on the compiled-in data: it carries the same CLDR
# data by another route (CLDR 48.0 in ICU 78.3, against this library's 48.2).
#
# What is pinned: the base image by digest, and the source tarball by the
# SHA-512 the Unicode Consortium publishes beside the release. The driver is
# compiled inside the image at run time and links only ICU, so the reference
# cannot reach the library it answers for.

FROM docker.io/library/debian@sha256:7792b1f7702a86946cd518db72b6a407302c3e9bc1635634368b878189e8221c

ARG ICU_VERSION=78.3
ARG ICU_TARBALL=icu4c-78.3-sources.tgz
ARG ICU_SHA512=04a49455e1489030c520a4bfd2664fa2171e7938d08f2acdbbcb1fda976639fd8b1f0704f2eec89ba59a7b6d118ceaab6ec5a096e40d9085a0895d91ce225245

RUN apt-get update \
 && apt-get install -y --no-install-recommends \
      ca-certificates curl g++ make pkg-config libc6-dev python3 \
 && rm -rf /var/lib/apt/lists/*

RUN cd /tmp \
 && curl -fsSLO "https://github.com/unicode-org/icu/releases/download/release-${ICU_VERSION}/${ICU_TARBALL}" \
 && printf '%s  %s\n' "${ICU_SHA512}" "${ICU_TARBALL}" | sha512sum -c - \
 && tar xzf "${ICU_TARBALL}" \
 && cd icu/source \
 && ./runConfigureICU Linux \
      --prefix=/usr/local \
      --disable-samples --disable-tests --disable-extras --disable-layoutex \
 && make -j"$(nproc)" \
 && make install \
 && ldconfig \
 && cd /tmp && rm -rf /tmp/icu /tmp/"${ICU_TARBALL}"

# So that the driver, compiled at run time against the mounted source, finds
# both the headers and the libraries without the caller spelling paths.
ENV LANG=C.UTF-8 LC_ALL=C.UTF-8
ENV LD_LIBRARY_PATH=/usr/local/lib

ENTRYPOINT []
CMD ["sh"]
