PHP_ARG_ENABLE([drawlist],
  [whether to enable drawlist support],
  [AS_HELP_STRING([--enable-drawlist], [Enable the drawlist draw list store extension])],
  [no])

if test "$PHP_DRAWLIST" != "no"; then
  dnl -ffp-contract=off: no fused multiply-add, so every platform rounds each step the same way.
  PHP_NEW_EXTENSION([drawlist],
    [src/drawlist.c src/boxes.c src/DrawPath.c src/DrawMatrix.c src/DrawStrokeStyle.c src/DrawSolidPaint.c src/DrawGradientPaint.c src/DrawGlyphRun.c src/DrawRecording.c src/DrawPicture.c src/DrawGroup.c src/DrawComparison.c src/pixels.c src/pixel_tables.c src/MuxFormat.c src/MuxImage.c src/muxing.c],
    [$ext_shared],, [-DZEND_ENABLE_STATIC_TSRMLS_CACHE=1 -ffp-contract=off])
  PHP_ADD_BUILD_DIR([$ext_builddir/src])
fi
