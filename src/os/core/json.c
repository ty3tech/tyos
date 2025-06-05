/*
  Copyright (C) 2011 Joseph A. Adams (joeyadams3.14159@gmail.com)
  All rights reserved.

  Permission is hereby granted, free of charge, to any person obtaining a copy
  of this software and associated documentation files (the "Software"), to deal
  in the Software without restriction, including without limitation the rights
  to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
  copies of the Software, and to permit persons to whom the Software is
  furnished to do so, subject to the following conditions:

  The above copyright notice and this permission notice shall be included in
  all copies or substantial portions of the Software.

  THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
  IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
  FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
  AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
  LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
  OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN
  THE SOFTWARE.
*/

#include "t3/json.h"
#include "t3/math.h"


#define JSON_NULL_TOKEN "null"



#define out_of_memory() do {                    \
		fprintf(stderr, "Out of memory.\n");    \
		exit(EXIT_FAILURE);                     \
	} while (0)



/* Sadly, strdup is not portable. */
static char *json_strdup(const json_t *json, const char *str) {
	return json->mem->strndup(str, JSON_MAX_STR_SIZE);

	// char *ret = (char*) json->cfg.mem->strndup(strlen(str) + 1, JSON_MAX_STR_SIZE);
	// if (ret == NULL)
	// 	out_of_memory();
	// strcpy(ret, str);
	// return ret;
}


#define is_space(c) ((c) == '\t' || (c) == '\n' || (c) == '\r' || (c) == ' ')
#define is_digit(c) ((c) >= '0' && (c) <= '9')


static json_global_cfg_t __global_cfg = {
	.indent_space = "  ",
	.serializer = {
		.naming_scheme = NAMING_SCHEME_SNAKE_CASE,		
		.omit_null_fields = false,
		.quote_keys = true,
		.key_converter = NULL,
		.value_converter = NULL,
	},
	.parser = {
		.naming_scheme = NAMING_SCHEME_SNAKE_CASE,
	},
};

static bool __json_initialized = false;

static void __json_init_global_cfg(void *args) {
	if (__json_initialized) return;
	__json_initialized = true;

#if OS_CAPS(CORE_EVENTS)
	event_init(&__global_cfg.on_error);
#endif
}

STARTUP_TASK(__json_init_global_cfg, SET_PRIORITY(PRIORITY_MIN, 20), NULL);



static bool parse_value     (json_t *json, const char **sp, json_node_t        **out);
static bool parse_string    (json_t *json, const char **sp, char            **out);
static bool parse_number    (const char **sp, double           *out);
static bool parse_array     (json_t *json, const char **sp, json_node_t        **out);
static bool parse_object    (json_t *json, const char **sp, json_node_t        **out);
static bool parse_hex16     (const char **sp, uint16_t         *out);

static bool expect_literal  (const char **sp, const char *str);
static void skip_space      (const char **sp);

static code_t emit_value              (const json_t *json, const json_node_t *node);
static code_t emit_value_indented     (const json_t *json, const json_node_t *node, const char *space, int indent_level);
static void emit_string             (const json_t *jsonsb, const char *str);
static void emit_number             (const json_t *json, double num);
static void emit_array              (const json_t *json, const json_node_t *array);
static void emit_array_indented     (const json_t *json, const json_node_t *array, const char *space, int indent_level);
static void emit_object             (const json_t *json, const json_node_t *object);
static void emit_object_indented    (const json_t *json, const json_node_t *object, const char *space, int indent_level);

static int write_hex16(char *out, uint16_t val);

static void append_node(json_node_t *parent, json_node_t *child);
static void prepend_node(json_node_t *parent, json_node_t *child);
static void append_member(json_node_t *object, char *key, json_node_t *value);

/* Assertion-friendly validity checks */
static bool tag_is_valid(unsigned int tag);
static bool number_is_valid(const char *num);

static void __json_init_storage(json_t *self, text_store_t *text_store);

static void __indent(str_builder_t *sb, const char *space, int indent_level) {
	if (space != NULL) {
		for (int i = 0; i < indent_level; i++) {
			sb_append(sb, (char *)space);
		}
	}
}

json_t *json_decode_str(const char *json_str, json_cfg_t *cfg) {
	json_t *result;
	if (cfg != NULL && cfg->mem != NULL) {
		result = cfg->mem->alloc(sizeof(json_t));
		
	} else {
		result = mem->alloc(sizeof(json_t));
	}

	if (result == NULL)
		out_of_memory();

	json_init(result, cfg);
	return json_decode(result, json_str);
}

json_t *json_decode(json_t *json, const char *json_str) {
	const char *s = json_str;
	json_node_t *ret = &json->root;
	
	skip_space(&s);
	if (!parse_value(json, &s, &ret))
		return NULL;
	
	skip_space(&s);
	if (*s != 0) {
		json_delete(ret);
		return NULL;
	}

	return json;
}

code_t json_encode(const json_t *json) {
	return json_encode_node((const json_node_t *)&json->root);
}

code_t json_encode_node(const json_node_t *node) {
	emit_value(node->json, node);
	sb_finish(node->json->sb);
	return CODE_SUCCESS;
}

code_t json_encode_string(const char *json_str, text_store_t *out) {
	json_t tmp;
	json_cfg_t cfg = JSON_CFG_DEF();
	cfg.text_store = out;
	json_init(&tmp, &cfg);
	emit_string(&tmp, json_str);
	sb_finish(tmp.sb);
	
	return CODE_SUCCESS;
}

code_t json_stringify(const json_t *json) {
	return json_stringify_node((const json_node_t *)&json->root);
}

code_t json_stringify_node(const json_node_t *node) {
	emit_value_indented(node->json, node, __global_cfg.indent_space, 0);
	sb_finish(node->json->sb);
	return CODE_SUCCESS;
}

void json_delete(json_node_t *node) {
	if (node != NULL) {
		json_remove_from_parent(node);
		
		switch (node->tag) {
			case JSON_STRING:
				node->json->mem->free(node->string_);
				break;
			case JSON_ARRAY:
			case JSON_OBJECT:
			{
				json_node_t *child, *next;
				for (child = node->children.head; child != NULL; child = next) {
					next = child->next;
					json_delete(child);
				}
				break;
			}
			default:;
		}
		
		node->json->mem->free(node);
	}
}

bool json_validate(const char *json) {
	const char *s = json;
	json_t tmp;
	json_init(&tmp, NULL);
	
	skip_space(&s);
	if (!parse_value(&tmp, &s, NULL))
		return false;
	
	skip_space(&s);
	if (*s != 0)
		return false;

	json_dispose(&tmp);
	
	return true;
}

json_node_t *json_find_element(json_node_t *array, int index)
{
	json_node_t *element;
	int i = 0;
	
	if (array == NULL || array->tag != JSON_ARRAY)
		return NULL;
	
	json_foreach(element, array) {
		if (i == index)
			return element;
		i++;
	}
	
	return NULL;
}

json_node_t *json_find_member(json_node_t *object, const char *name)
{
	json_node_t *member;
	
	if (object == NULL || object->tag != JSON_OBJECT)
		return NULL;
	
	json_foreach(member, object)
		if (strcmp(member->key, name) == 0)
			return member;
	
	return NULL;
}

json_node_t *json_first_child(const json_node_t *node)
{
	if (node != NULL && (node->tag == JSON_ARRAY || node->tag == JSON_OBJECT))
		return node->children.head;
	return NULL;
}

json_node_t *json_mknode(json_t *json, json_tag_t tag, void *value) {
	json_node_t *ret = (json_node_t*)json->mem->calloc(1, sizeof(json_node_t));
	json_node_init(ret, json, tag, value);
	if (ret == NULL)
		out_of_memory();
	ret->tag = tag;
	return ret;
}

json_node_t *json_mknull(json_t *json) {
	return json_mknode(json, JSON_NULL, NULL);
}

json_node_t *json_mkbool(json_t *json, bool b) {
	json_node_t *ret = json_mknode(json, JSON_BOOL, &b);
	ret->bool_ = b;
	return ret;
}

static json_node_t *mkstring(json_t *json, char *s) {
	json_node_t *ret = json_mknode(json, JSON_STRING, s);
	ret->string_ = s;
	return ret;
}

json_node_t *json_mkstring(json_t *json, const char *s) {
	return mkstring(json, json_strdup(json, s));
}

json_node_t *json_mknumber(json_t *json, double n) {
	json_node_t *node = json_mknode(json, JSON_NUMBER, &n);
	node->number_ = n;
	return node;
}

json_node_t *json_mkarray(json_t *json) {
	return json_mknode(json, JSON_ARRAY, NULL);
}

json_node_t *json_mkobject(json_t *json) {
	return json_mknode(json, JSON_OBJECT, NULL);
}

static void append_node(json_node_t *parent, json_node_t *child)
{
	child->parent = parent;
	child->prev = parent->children.tail;
	child->next = NULL;
	
	if (parent->children.tail != NULL)
		parent->children.tail->next = child;
	else
		parent->children.head = child;
	parent->children.tail = child;
}

static void prepend_node(json_node_t *parent, json_node_t *child)
{
	child->parent = parent;
	child->prev = NULL;
	child->next = parent->children.head;
	
	if (parent->children.head != NULL)
		parent->children.head->prev = child;
	else
		parent->children.tail = child;
	parent->children.head = child;
}

static void append_member(json_node_t *object, char *key, json_node_t *value)
{
	value->key = key;
	append_node(object, value);
}

void json_append_element(json_node_t *array, json_node_t *element)
{
	assert(array->tag == JSON_ARRAY);
	assert(element->parent == NULL);
	
	append_node(array, element);
}

void json_prepend_element(json_node_t *array, json_node_t *element)
{
	assert(array->tag == JSON_ARRAY);
	assert(element->parent == NULL);
	
	prepend_node(array, element);
}

void json_append_member(json_node_t *object, const char *key, json_node_t *value)
{
	assert(object->tag == JSON_OBJECT);
	assert(value->parent == NULL);
	
	append_member(object, json_strdup(object->json, key), value);
}

void json_prepend_member(json_node_t *object, const char *key, json_node_t *value)
{
	assert(object->tag == JSON_OBJECT);
	assert(value->parent == NULL);
	
	value->key = json_strdup(object->json, key);
	prepend_node(object, value);
}

void json_remove_from_parent(json_node_t *node)
{
	// TODO: should this return the node? or assume we want to delete it?
	// remove generally doesn't imply disposal...
	json_node_t *parent = node->parent;
	
	if (parent != NULL) {
		if (node->prev != NULL)
			node->prev->next = node->next;
		else
			parent->children.head = node->next;
		if (node->next != NULL)
			node->next->prev = node->prev;
		else
			parent->children.tail = node->prev;
		
		free(node->key);
		
		node->parent = NULL;
		node->prev = node->next = NULL;
		node->key = NULL;
	}
}

static bool parse_value(json_t *json, const char **sp, json_node_t **out)
{
	const char *s = *sp;
	
	switch (*s) {
		case 'n':
			if (expect_literal(&s, JSON_NULL_TOKEN)) {
				if (out)
					*out = json_mknull(json);
				*sp = s;
				return true;
			}
			return false;
		
		case 'f':
			if (expect_literal(&s, "false")) {
				if (out)
					*out = json_mkbool(json, false);
				*sp = s;
				return true;
			}
			return false;
		
		case 't':
			if (expect_literal(&s, "true")) {
				if (out)
					*out = json_mkbool(json, true);
				*sp = s;
				return true;
			}
			return false;
		
		case '"': {
			char *str;
			if (parse_string(json, &s, out ? &str : NULL)) {
				if (out)
					*out = mkstring(json, str);
				*sp = s;
				return true;
			}
			return false;
		}
		
		case '[':
			if (parse_array(json, &s, out)) {
				*sp = s;
				return true;
			}
			return false;
		
		case '{':
			if (parse_object(json, &s, out)) {
				*sp = s;
				return true;
			}
			return false;
		
		default: {
			double num;
			if (parse_number(&s, out ? &num : NULL)) {
				if (out)
					*out = json_mknumber(json, num);
				*sp = s;
				return true;
			}
			return false;
		}
	}
}

static bool parse_array(json_t *json, const char **sp, json_node_t **out)
{
	const char *s = *sp;
	json_node_t *ret = out ? json_mkarray(json) : NULL;
	json_node_t *element;
	
	if (*s++ != '[')
		goto failure;
	skip_space(&s);
	
	if (*s == ']') {
		s++;
		goto success;
	}
	
	for (;;) {
		if (!parse_value(json, &s, out ? &element : NULL))
			goto failure;
		skip_space(&s);
		
		if (out)
			json_append_element(ret, element);
		
		if (*s == ']') {
			s++;
			goto success;
		}
		
		if (*s++ != ',')
			goto failure;
		skip_space(&s);
	}
	
success:
	*sp = s;
	if (out)
		*out = ret;
	return true;

failure:
	json_delete(ret);
	return false;
}

static bool parse_object(json_t *json, const char **sp, json_node_t **out)
{
	const char *s = *sp;
	json_node_t *ret = out ? json_mkobject(json) : NULL;
	char *key;
	json_node_t *value;
	
	if (*s++ != '{')
		goto failure;
	skip_space(&s);
	
	if (*s == '}') {
		s++;
		goto success;
	}
	
	for (;;) {
		if (!parse_string(json, &s, out ? &key : NULL))
			goto failure;
		skip_space(&s);
		
		if (*s++ != ':')
			goto failure_free_key;
		skip_space(&s);
		
		if (!parse_value(json, &s, out ? &value : NULL))
			goto failure_free_key;
		skip_space(&s);
		
		if (out)
			append_member(ret, key, value);
		
		if (*s == '}') {
			s++;
			goto success;
		}
		
		if (*s++ != ',')
			goto failure;
		skip_space(&s);
	}
	
success:
	*sp = s;
	if (out)
		*out = ret;
	return true;

failure_free_key:
	if (out)
		free(key);
failure:
	json_delete(ret);
	return false;
}

static bool parse_string(json_t *json, const char **sp, char **out) {
	str_builder_t *sb = json->sb;
	const char *s = *sp;
	char tmp[5] = {0};
		/* enough space for a UTF-8 character */
	char *b = tmp;
	
	if (*s++ != '"')
		return false;
	
	// if (out) {
	// 	sb_init(&sb);
	// 	sb_need(&sb, 4);
	// 	b = sb.cur;
	// } else {
	// 	b = throwaway_buffer;
	// }
	
	while (*s != '"') {
		unsigned char c = *s++;
		
		/* Parse next character, and write it to b. */
		if (c == '\\') {
			c = *s++;
			switch (c) {
				case '"':
				case '\\':
				case '/':
					*b++ = c;
					break;
				case 'b':
					*b++ = '\b';
					break;
				case 'f':
					*b++ = '\f';
					break;
				case 'n':
					*b++ = '\n';
					break;
				case 'r':
					*b++ = '\r';
					break;
				case 't':
					*b++ = '\t';
					break;
				case 'u':
				{
					uint16_t uc, lc;
					char32_t unicode;
					
					if (!parse_hex16(&s, &uc))
						goto failed;
					
					if (uc >= 0xD800 && uc <= 0xDFFF) {
						/* Handle UTF-16 surrogate pair. */
						if (*s++ != '\\' || *s++ != 'u' || !parse_hex16(&s, &lc))
							goto failed; /* Incomplete surrogate pair. */
						if (!utf8_from_surrogate_pair(uc, lc, &unicode))
							goto failed; /* Invalid surrogate pair. */
					} else if (uc == 0) {
						/* Disallow "\u0000". */
						goto failed;
					} else {
						unicode = uc;
					}
					
					b += utf8_write_char(unicode, b);
					break;
				}
				default:
					/* Invalid escape */
					goto failed;
			}
		} else if (c <= 0x1F) {
			/* Control characters are not allowed in string literals. */
			goto failed;
		} else {
			/* Validate and echo a UTF-8 character. */
			int len;
			
			s--;
			len = utf8_validate_cz(s);
			if (len == 0)
				goto failed; /* Invalid UTF-8 character. */
			
			while (len--)
				*b++ = *s++;
		}
		
		/*
		 * Update sb to know about the new bytes,
		 * and set up b to write another character.
		 */
		sb_append(sb, b);
		// if (out) {
		// 	sb.cur = b;
		// 	sb_need(&sb, 4);
		// 	b = sb.cur;
		// } else {
		// 	b = throwaway_buffer;
		// }
		b = tmp;
	}
	s++;
	
	// if (out)
	// 	*out = sb_finish(&sb);
	// *sp = s;
	return true;

failed:
	// if (out)
	// 	sb_free(&sb);
	return false;
}

/*
 * The JSON spec says that a number shall follow this precise pattern
 * (spaces and quotes added for readability):
 *	 '-'? (0 | [1-9][0-9]*) ('.' [0-9]+)? ([Ee] [+-]? [0-9]+)?
 *
 * However, some JSON parsers are more liberal.  For instance, PHP accepts
 * '.5' and '1.'.  JSON.parse accepts '+3'.
 *
 * This function takes the strict approach.
 */
bool parse_number(const char **sp, double *out) {
	const char *s = *sp;

	/* '-'? */
	if (*s == '-')
		s++;

	/* (0 | [1-9][0-9]*) */
	if (*s == '0') {
		s++;
	} else {
		if (!is_digit(*s))
			return false;
		do {
			s++;
		} while (is_digit(*s));
	}

	/* ('.' [0-9]+)? */
	if (*s == '.') {
		s++;
		if (!is_digit(*s))
			return false;
		do {
			s++;
		} while (is_digit(*s));
	}

	/* ([Ee] [+-]? [0-9]+)? */
	if (*s == 'E' || *s == 'e') {
		s++;
		if (*s == '+' || *s == '-')
			s++;
		if (!is_digit(*s))
			return false;
		do {
			s++;
		} while (is_digit(*s));
	}

	if (out)
		*out = strtod(*sp, NULL);

	*sp = s;
	return true;
}

static void skip_space(const char **sp) {
	const char *s = *sp;
	while (is_space(*s)) {
		s++;
	}
	*sp = s;
}

static code_t emit_value(const json_t *json, const json_node_t *node) {
	if (!tag_is_valid(node->tag)) {
		return error(CODE_PARSE_FAIL, "invalid JSON node tag: %d", node->tag);
	}
	str_builder_t *sb = json->sb;
	switch (node->tag) {
		case JSON_NULL:
			sb_append(sb, JSON_NULL_TOKEN);
			break;
		case JSON_BOOL:
			sb_append(sb, node->bool_ ? "true" : "false");
			break;
		case JSON_STRING:
			emit_string(json, node->string_);
			break;
		case JSON_NUMBER:
			emit_number(json, node->number_);
			break;
		case JSON_ARRAY:
			emit_array(json, node);
			break;
		case JSON_OBJECT:
			emit_object(json, node);
			break;
		default:
			return error(CODE_INVALID_SELECTION, "invalid JSON node tag: %d", node->tag);
	}
	return CODE_SUCCESS;
}

static code_t emit_value_indented(const json_t *json, const json_node_t *node, const char *space, int indent_level) {
	if (!tag_is_valid(node->tag)) {
		return error(CODE_PARSE_FAIL, "invalid JSON node tag: %d", node->tag);
	}
	str_builder_t *sb = json->sb;
	switch (node->tag) {
		case JSON_NULL:
			sb_append(sb, JSON_NULL_TOKEN);
			break;
		case JSON_BOOL:
			sb_append(sb, node->bool_ ? "true" : "false");
			break;
		case JSON_STRING:
			emit_string(json, node->string_);
			break;
		case JSON_NUMBER:
			emit_number(json, node->number_);
			break;
		case JSON_ARRAY:
			emit_array_indented(json, node, space, indent_level);
			break;
		case JSON_OBJECT:
			emit_object_indented(json, node, space, indent_level);
			break;
		default:
			return error(CODE_INVALID_SELECTION, "invalid JSON node tag: %d", node->tag);
	}
	return CODE_SUCCESS;
}

static void emit_array(const json_t *json, const json_node_t *array) {
	str_builder_t *sb = json->sb;
	const json_node_t *element;
	
	sb_append_char(sb, '[');
	json_foreach(element, array) {
		emit_value(json, element);
		if (element->next != NULL) {
			sb_append_char(sb, ',');
		}
	}
	sb_append_char(sb, ']');
}

static void emit_array_indented(const json_t *json, const json_node_t *array, const char *space, int indent_level) {
	str_builder_t *sb = json->sb;
	const json_node_t *element = array->children.head;
	
	if (element == NULL) {
		sb_append(sb, "[]");
		return;
	}
	
	sb_append_line(sb, "[");
	while (element != NULL) {
		__indent(sb, space, indent_level + 1);
		emit_value_indented(json, element, space, indent_level + 1);
		
		element = element->next;
		sb_append_line(sb, element != NULL ? "," : "");
	}
	__indent(sb, space, indent_level);
	sb_append_char(sb, ']');
}

static void emit_object(const json_t *json, const json_node_t *object) {
	str_builder_t *sb = json->sb;
	const json_node_t *member;
	
	sb_append_char(sb, '{');
	json_foreach(member, object) {
		if (__global_cfg.serializer.quote_keys) {
			sb_append_char(sb, '"');
		}
		sb_append(sb, member->key);
		if (__global_cfg.serializer.quote_keys) {
			sb_append_char(sb, '"');
		}
		sb_append_char(sb, ':');
		emit_value(json, member);
		if (member->next != NULL) {
			sb_append_char(sb, ',');
		}
	}
	sb_append_char(sb, '}');
}

static void emit_object_indented(const json_t *json, const json_node_t *object, const char *space, int indent_level) {
	str_builder_t *sb = json->sb;
	const json_node_t *member = object->children.head;
	
	if (member == NULL) {
		sb_append(sb, "{}");
		return;
	}
	
	sb_append_line(sb, "{");
	while (member != NULL) {
		__indent(sb, space, indent_level + 1);
		if (__global_cfg.serializer.quote_keys) {
			sb_append_char(sb, '"');
		}
		sb_append(sb, member->key);
		if (__global_cfg.serializer.quote_keys) {
			sb_append_char(sb, '"');
		}
		sb_append(sb, ": ");
		emit_value_indented(json, member, space, indent_level + 1);
		
		member = member->next;
		sb_append_line(sb, member != NULL ? "," : "");
	}
	__indent(sb, space, indent_level);
	sb_append_char(sb, '}');
}

static void emit_string(const json_t *json, const char *str) {
	str_builder_t *sb = json->sb;
	bool escape_unicode = false;
	const char *s = str;
	
	assert(utf8_validate(str));
	
	/*
	 * 14 bytes is enough space to write up to two
	 * \uXXXX escapes and two quotation marks.
	 */
	char tmp[14];
	char *b = tmp;
	// sb_need(out, 14);
	// b = out->cur;
	
	sb_append_char(sb, '"');
	// *b++ = '"';
	while (*s != 0) {
		unsigned char c = *s++;
		
		/* Encode the next character, and write it to b. */
		switch (c) {
			case '"':
				*b++ = '\\';
				*b++ = '"';
				break;
			case '\\':
				*b++ = '\\';
				*b++ = '\\';
				break;
			case '\b':
				*b++ = '\\';
				*b++ = 'b';
				break;
			case '\f':
				*b++ = '\\';
				*b++ = 'f';
				break;
			case '\n':
				*b++ = '\\';
				*b++ = 'n';
				break;
			case '\r':
				*b++ = '\\';
				*b++ = 'r';
				break;
			case '\t':
				*b++ = '\\';
				*b++ = 't';
				break;
			default: {
				int len;
				
				s--;
				len = utf8_validate_cz(s);
				
				if (len == 0) {
					/*
					 * Handle invalid UTF-8 character gracefully in production
					 * by writing a replacement character (U+FFFD)
					 * and skipping a single byte.
					 *
					 * This should never happen when assertions are enabled
					 * due to the assertion at the beginning of this function.
					 */
					assert(false);
					if (escape_unicode) {
						strcpy(b, "\\uFFFD");
						b += 6;
					} else {
						*b++ = 0xEF;
						*b++ = 0xBF;
						*b++ = 0xBD;
					}
					s++;
				} else if (c < 0x1F || (c >= 0x80 && escape_unicode)) {
					/* Encode using \u.... */
					uint32_t unicode;
					
					s += utf8_read_char(s, &unicode);
					
					if (unicode <= 0xFFFF) {
						*b++ = '\\';
						*b++ = 'u';
						b += write_hex16(b, unicode);
					} else {
						/* Produce a surrogate pair. */
						uint16_t uc, lc;
						assert(unicode <= 0x10FFFF);
						utf8_to_surrogate_pair(unicode, &uc, &lc);
						*b++ = '\\';
						*b++ = 'u';
						b += write_hex16(b, uc);
						*b++ = '\\';
						*b++ = 'u';
						b += write_hex16(b, lc);
					}
				} else {
					/* Write the character directly. */
					while (len--)
						*b++ = *s++;
				}
				
				break;
			}
		}
	
		/*
		 * Update *out to know about the new bytes,
		 * and set up b to write another encoded character.
		 */
		sb_append(sb, b);
		b = tmp;
		// out->cur = b;
		// sb_need(out, 14);
		// b = out->cur;
	}
	// *b++ = '"';
	sb_append_char(sb, '"');
	
	// out->cur = b;
}

static void emit_number(const json_t *json, double num) {
	/*
	 * This isn't exactly how JavaScript renders numbers,
	 * but it should produce valid JSON for reasonable numbers
	 * preserve precision well enough, and avoid some oddities
	 * like 0.3 -> 0.299999999999999988898 .
	 */
	str_builder_t *sb = json->sb;
	char buf[64];
	sprintf(buf, "%.16g", num);
	
	if (number_is_valid(buf)) {
		sb_append(sb, buf);
	} else {
		sb_append(sb, JSON_NULL_TOKEN);
	}
}

static bool tag_is_valid(unsigned int tag)
{
	return (/* tag >= JSON_NULL && */ tag <= JSON_OBJECT);
}

static bool number_is_valid(const char *num) {
	return (parse_number(&num, NULL) && *num == '\0');
}

static bool expect_literal(const char **sp, const char *str) {
	const char *s = *sp;
	
	while (*str != '\0')
		if (*s++ != *str++)
			return false;
	
	*sp = s;
	return true;
}

/*
 * Parses exactly 4 hex characters (capital or lowercase).
 * Fails if any input chars are not [0-9A-Fa-f].
 */
static bool parse_hex16(const char **sp, uint16_t *out) {
	const char *s = *sp;
	uint16_t ret = 0;
	uint16_t i;
	uint16_t tmp;
	char c;

	for (i = 0; i < 4; i++) {
		c = *s++;
		if (c >= '0' && c <= '9')
			tmp = c - '0';
		else if (c >= 'A' && c <= 'F')
			tmp = c - 'A' + 10;
		else if (c >= 'a' && c <= 'f')
			tmp = c - 'a' + 10;
		else
			return false;

		ret <<= 4;
		ret += tmp;
	}
	
	if (out)
		*out = ret;
	*sp = s;
	return true;
}

/*
 * Encodes a 16-bit number into hexadecimal,
 * writing exactly 4 hex chars.
 */
static int write_hex16(char *out, uint16_t val)
{
	const char *hex = "0123456789ABCDEF";
	
	*out++ = hex[(val >> 12) & 0xF];
	*out++ = hex[(val >> 8)  & 0xF];
	*out++ = hex[(val >> 4)  & 0xF];
	*out++ = hex[ val        & 0xF];
	
	return 4;
}

bool json_check(const json_node_t *node, char errmsg[256])
{
	#define problem(...) do { \
			if (errmsg != NULL) \
				snprintf(errmsg, 256, __VA_ARGS__); \
			return false; \
		} while (0)
	
	if (node->key != NULL && !utf8_validate(node->key))
		problem("key contains invalid UTF-8");
	
	if (!tag_is_valid(node->tag))
		problem("tag is invalid (%u)", node->tag);
	
	if (node->tag == JSON_BOOL) {
		if (node->bool_ != false && node->bool_ != true)
			problem("bool_ is neither false (%d) nor true (%d)", (int)false, (int)true);
	} else if (node->tag == JSON_STRING) {
		if (node->string_ == NULL)
			problem("string_ is NULL");
		if (!utf8_validate(node->string_))
			problem("string_ contains invalid UTF-8");
	} else if (node->tag == JSON_ARRAY || node->tag == JSON_OBJECT) {
		json_node_t *head = node->children.head;
		json_node_t *tail = node->children.tail;
		
		if (head == NULL || tail == NULL) {
			if (head != NULL)
				problem("tail is NULL, but head is not");
			if (tail != NULL)
				problem("head is NULL, but tail is not");
		} else {
			json_node_t *child;
			json_node_t *last = NULL;
			
			if (head->prev != NULL)
				problem("First child's prev pointer is not NULL");
			
			for (child = head; child != NULL; last = child, child = child->next) {
				if (child == node)
					problem("node is its own child");
				if (child->next == child)
					problem("child->next == child (cycle)");
				if (child->next == head)
					problem("child->next == head (cycle)");
				
				if (child->parent != node)
					problem("child does not point back to parent");
				if (child->next != NULL && child->next->prev != child)
					problem("child->next does not point back to child");
				
				if (node->tag == JSON_ARRAY && child->key != NULL)
					problem("Array element's key is not NULL");
				if (node->tag == JSON_OBJECT && child->key == NULL)
					problem("Object member's key is NULL");
				
				if (!json_check(child, errmsg))
					return false;
			}
			
			if (last != tail)
				problem("tail does not match pointer found by starting at head and following next links");
		}
	}
	
	return true;
	
	#undef problem
}

void json_node_init(json_node_t *self, json_t *json, json_tag_t tag, void *value) {
	self->json = json;
	self->tag = tag;
	self->children.head = NULL;
	self->children.tail = NULL;
	self->parent = NULL;
	self->next = NULL;
	self->prev = NULL;
	self->string_ = NULL;

	if (value != NULL) {
		if (tag == JSON_STRING) {
			self->string_ = (char *)value;
		} else if (tag == JSON_NUMBER) {
			self->number_ = *(double *)value;
		} else if (tag == JSON_BOOL) {
			self->bool_ = *(bool *)value;
		}
	};
}

static void __json_init_storage(json_t *self, text_store_t *text_store) {
	if (text_store == NULL || text_store->type == TEXT_STORE_TYPE_NONE) {
		// TODO: Use a default text store? alloc a stream? need to track that it's allocated so
		// it can be disposed of later...
		blob_t *buf = blob_alloc(1024);
		stream_t *stream = self->mem->alloc(sizeof(stream_t));
		bin_stream_init(stream, buf->ibuf, NULL, DATABOUNDS_EXPAND);
		self->sb = self->mem->alloc(sizeof(str_builder_t));
		sb_init(self->sb, stream);
	} else if (text_store->type == TEXT_STORE_TYPE_BUF) {
		stream_t *stream = self->mem->alloc(sizeof(stream_t));
		bin_stream_init(stream, text_store->buf, NULL, DATABOUNDS_EXPAND);
		sb_init(self->sb, stream);
	} else if (text_store->type == TEXT_STORE_TYPE_STREAM) {
		sb_init(self->sb, text_store->stream);
	} else if (text_store->type == TEXT_STORE_TYPE_STR_BUILDER) {
		self->sb = text_store->sb;
	}
}

void json_init(json_t *self, json_cfg_t *cfg) {
	self->mem = cfg != NULL && cfg->mem != NULL ? cfg->mem : mem;
	__json_init_storage(self, cfg != NULL ? cfg->text_store : NULL);
	json_node_init(&self->root, self, cfg ? cfg->root_node_type : JSON_OBJECT, cfg ? cfg->root_node_value : NULL);
}

void json_dispose(json_t *self) {
	json_delete(&self->root);
	sb_dispose(self->sb);
}