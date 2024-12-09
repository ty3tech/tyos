#pragma once


#include "t3/core.h"


void strclr(str_t *self);
code_t strset(str_t *str, char_t *text, str_len_t len);
code_t strla(str_t *self, char_t *text, str_len_t len);
str_t strl(char_t *text, str_len_t len, bool copy_text);
code_t stra(str_t *self, char_t *text);
str_t str(char_t *text, bool copy_text);
len_t strsize(char_t *str);
char_t *strclone(char_t *src);
bool strempty(char_t *str);
void str_dispose(str_t *str);