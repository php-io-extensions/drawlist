#ifndef PHP_DRAWLIST_H
#define PHP_DRAWLIST_H

extern zend_module_entry drawlist_module_entry;
#define phpext_drawlist_ptr &drawlist_module_entry

#define PHP_DRAWLIST_VERSION "0.11.0"

#if defined(ZTS) && defined(COMPILE_DL_DRAWLIST)
ZEND_TSRMLS_CACHE_EXTERN()
#endif

#endif
