# Security Policy

## Supported versions

ext-drawlist is pre-1.0. No 0.x release receives security fixes or advisories; fixes land in
the next release line. Security support starts with 1.0.

| Version | Security fixes |
|---------|----------------|
| < 1.0   | No             |

## Reporting a vulnerability

Please don't open a public issue for a security problem.

Report it privately through GitHub: the **Report a vulnerability** button on the
[php-io-extensions/drawlist](https://github.com/php-io-extensions/drawlist) repository's
**Security** tab. If that isn't available, email **info@projectsaturnstudios.com**.

Include what you found, the affected version, your platform and PHP build (NTS or ZTS), the
calls that trigger it, and steps to reproduce. Reports are read
by the maintainers and answered as soon as we can.

## What the extension touches

ext-drawlist is plain C on the Zend API. It opens no file, socket or device, links no system
library, and reads and writes no memory but its own and the PHP values it is given. It draws
nothing: it keeps paths, paints, recorded calls and a tree, and answers boxes and rects.

- **Input.** Every number is checked as it is given: a segment as it is built or as a list is
  read, a matrix, a stroke style and a paint as they are constructed. A list of segments is read
  whole before it is kept: every kind is known, every entry has its kind's numbers and the first
  is `M`. Anything else is refused with a `DrawListException`, and nothing is kept.
- **Values it holds.** What it keeps is its own objects, or subclasses of them. It never reads a
  property of one. The only methods it calls are the ones `DrawPicture::replay()` is documented
  to call on the object it is given; the two fill-rule values that call takes are held only
  while it runs.
- **Memory.** Paths, recordings, a group's children and what a comparison last saw grow as they
  are used and are freed with the object that holds them. Every object held is reported to the
  cycle collector.

A report is welcome for any way to make the store read or write outside its own memory, or to
crash it with an argument it should have refused.
