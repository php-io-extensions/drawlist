PHP_ARG_ENABLE([drawlist],
  [whether to enable drawlist support],
  [AS_HELP_STRING([--enable-drawlist], [Enable the drawlist draw list store extension])],
  [no])

if test "$PHP_DRAWLIST" != "no"; then
  dnl mux_gd() reads a GdImage through libgd's header and links nothing: the header PHP's bundled libgd installs, or
  dnl the machine's. Without one it is not built.
  AC_MSG_CHECKING([for libgd's gd.h])
  DRAWLIST_GD_CFLAGS=
  for i in "$phpincludedir/ext/gd/libgd" "`pkg-config --variable=includedir gdlib 2>/dev/null`" /usr/include /usr/local/include /opt/homebrew/include; do
    if test -n "$i" && test -f "$i/gd.h"; then
      DRAWLIST_GD_CFLAGS="-DDRAWLIST_GD=1"
      test "$i" = /usr/include || DRAWLIST_GD_CFLAGS="$DRAWLIST_GD_CFLAGS -I$i"
      break
    fi
  done
  AS_VAR_IF([DRAWLIST_GD_CFLAGS], [], [AC_MSG_RESULT([no, so no mux_gd()])], [AC_MSG_RESULT([$i/gd.h])])

  dnl -ffp-contract=off: no fused multiply-add, so every platform rounds each step the same way.
  PHP_NEW_EXTENSION([drawlist],
    [src/drawlist.c src/boxes.c src/DrawPath.c src/DrawMatrix.c src/DrawStrokeStyle.c src/DrawSolidPaint.c src/DrawGradientPaint.c src/DrawGlyphRun.c src/DrawImage.c src/DrawRecording.c src/DrawPicture.c src/DrawGroup.c src/DrawComparison.c src/pixels.c src/pixel_tables.c src/MuxFormat.c src/MuxImage.c src/muxing.c src/gd.c],
    [$ext_shared],, [-DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -ffp-contract=off $DRAWLIST_GD_CFLAGS])
  PHP_ADD_BUILD_DIR([$ext_builddir/src])
fi
