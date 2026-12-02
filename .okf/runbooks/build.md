---
type: Runbook
title: Build, install, test
description: Scratch build with gen_stub, the two installers, Pest.
resource: install-macos.sh
tags: [build, linux, macos, pest]
status: draft
generated: { by: claude-opus/5.5, at: 2026-12-01T05:08:36Z }
sources:
  - id: mac
    resource: install-macos.sh
    title: install-macos.sh
  - id: debian
    resource: install-debian-trixie.sh
    title: install-debian-trixie.sh
---

# Overview

No system library needed: php-dev and a C compiler.

Pest runs from a scratch directory too, so no `vendor/` lands in the package: copy `composer.json` and `phpunit.xml` there, link `tests` into it, `composer install`, then `php -d extension=<scratch>/modules/drawlist.so -d memory_limit=128M vendor/bin/pest`. A memory fault shows under macOS guard malloc: the same command with `USE_ZEND_ALLOC=0 ZEND_DONT_UNLOAD_MODULES=1 DYLD_INSERT_LIBRARIES=/usr/lib/libgmalloc.dylib`.

Dev loop: copy `config.m4 php_drawlist.h src stubs` to a scratch dir, `phpize`, `php build/gen_stub.php stubs`, `./configure --enable-drawlist --with-php-config=… CFLAGS="-g -O2 -Wall -Wextra"`, `make`. Copy `stubs/*_arginfo.h` back after a stub edit. Run Pest with `-d extension=<scratch>/modules/drawlist.so`. No warning from `src/` is acceptable; the linker's `-undefined suppress is deprecated` on macOS is PHP's own. Do not run `phpize --clean` in the package: it deletes `tests/*.php`.

macOS (`install-macos.sh`): builds in a temp copy for php@8.4 and php@8.4-zts, ad-hoc signs, writes `30-drawlist.ini`.[^mac]

Linux (`install-debian-trixie.sh`): builds in place, installs `drawlist.so`, writes `30-drawlist.ini`, removes build output.[^debian] Run it in a copy of the package, not the checkout. `git archive` leaves out `tests/`, `phpunit.xml` and `.okf` (`.gitattributes` marks them export-ignore), so a copy made that way needs `tests/`, `phpunit.xml` and `composer.json` added before Pest runs; Pest then runs against the installed extension with no `-d extension`. For the `-Wall -Wextra` check, build a second copy with `phpize`, `./configure --enable-drawlist CFLAGS="-g -O2 -Wall -Wextra"` and `make`.

`config.m4` passes `-ffp-contract=off`. Without it the compiler may fuse the multiply-adds of a point through a matrix (`a * x + c * y + e`), and the numbers differ from a PHP implementation of the same arithmetic. Check on arm64 with `objdump -d` over the objects in `src/.libs`, counting `fmadd`: 0.

`src/pixel_tables.c` is written by `php tools/pixel-tables.php` from the package root, which prints the SHA-256 of the tile and of the back table; [Muxing](/api/muxing.md#tables) records both. It is run only to change a table: the build does not run it.

To test a consumer without the ext, run with a `PHP_INI_SCAN_DIR` that omits `30-drawlist.ini`; `php -n` drops every other conf.d extension too.

[^mac]: install-macos.sh
[^debian]: install-debian-trixie.sh
