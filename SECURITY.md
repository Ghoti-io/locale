# Reporting a vulnerability

Report it privately, through GitHub's private vulnerability reporting on this
repository (the Security tab, "Report a vulnerability"), rather than in a
public issue. The input, the call that misbehaves, the commit you tested and
the platform are what make a report easiest to act on.

## No support and no warranty

This library has not been released, and no version of it is supported. Nothing
here promises a response, a fix, a timeline, an advisory or credit.

The library is distributed under the GNU Lesser General Public License version
3, WITHOUT ANY WARRANTY; without even the implied warranty of MERCHANTABILITY
or FITNESS FOR A PARTICULAR PURPOSE. The disclaimer of warranty and the
limitation of liability are sections 15 and 16 of the GNU General Public
License (`COPYING`), which the Lesser General Public License incorporates.
Nothing in this file, or anywhere else in the documentation, changes them.

## What is worth reporting

The library reads no file and no network data: its data is compiled in, and
the only input a caller gives it is a short key to look up. The shapes worth a
report:

- A read or write outside a buffer, or undefined behavior, reached from any
  argument to a public function.
- A download that `tools/cldr/fetch.sh` or the generator accepts although it
  does not match the digest in `tools/cldr/MANIFEST`.

Once the library loads locale packs, a pack is untrusted input, and anything a
pack can make it do beyond its documented limits belongs here too.
