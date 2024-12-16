#include "t3/net/ip.h"
#include <ctype.h>
#include "t3/core/log.h"



#if OS_CAPS(NET_IP)


// TODO: abstract this to HAL? have a base implementation in core that is overridden by the HAL


#define ip_isdigit(c)             isdigit((unsigned char)(c))
#define ip_isdigit(c)             isdigit((unsigned char)(c))
#define ip_isxdigit(c)            isxdigit((unsigned char)(c))
#define ip_islower(c)             islower((unsigned char)(c))
#define ip_isspace(c)             isspace((unsigned char)(c))
#define ip_isupper(c)             isupper((unsigned char)(c))
#define ip_tolower(c)             tolower((unsigned char)(c))
#define ip_toupper(c)             toupper((unsigned char)(c))

#define ip4_addr_set_u32(dest_ipaddr, src_u32) ((dest_ipaddr)->addr = (src_u32))

#define PP_HTONL(x) ((((x) & (unsigned)0x000000ffUL) << 24) | \
                    (((x) & (unsigned)0x0000ff00UL) <<  8) | \
                    (((x) & (unsigned)0x00ff0000UL) >>  8) | \
                    (((x) & (unsigned)0xff000000UL) >> 24))

#if !defined(ip_htonl)
/**
 * Convert an u32_t from host- to network byte order.
 *
 * @param n u32_t in host byte order
 * @return n in network byte order
 */
unsigned ip_htonl(unsigned n)
{
    return PP_HTONL(n);
}
#endif /* lwip_htonl */


__attribute__((weak)) code_t ip_addr_parse(str_t ip_str, unsigned *addr) {
    unsigned int val;
    unsigned char base;
    char c;
    unsigned int parts[4];
    unsigned int *pp = parts;

    const char *cp = ip_str.text;
  c = *cp;
  for (;;) {
    /*
     * Collect number up to ``.''.
     * Values are specified as for C:
     * 0x=hex, 0=octal, 1-9=decimal.
     */
    if (!ip_isdigit(c)) {
      return CODE_PARSE_FAIL;
    }
    val = 0;
    base = 10;
    if (c == '0') {
      c = *++cp;
      if (c == 'x' || c == 'X') {
        base = 16;
        c = *++cp;
      } else {
        base = 8;
      }
    }
    for (;;) {
      if (ip_isdigit(c)) {
        if((base == 8) && ((unsigned int)(c - '0') >= 8))
          break;
        val = (val * base) + (unsigned int)(c - '0');
        c = *++cp;
      } else if (base == 16 && ip_isxdigit(c)) {
        val = (val << 4) | (unsigned int)(c + 10 - (ip_islower(c) ? 'a' : 'A'));
        c = *++cp;
      } else {
        break;
      }
    }
    if (c == '.') {
      /*
       * Internet format:
       *  a.b.c.d
       *  a.b.c   (with c treated as 16 bits)
       *  a.b (with b treated as 24 bits)
       */
      if (pp >= parts + 3) {
        return CODE_PARSE_FAIL;
      }
      *pp++ = val;
      c = *++cp;
    } else {
      break;
    }
  }
  /*
   * Check for trailing characters.
   */
  if (c != '\0' && !ip_isspace(c)) {
    return CODE_PARSE_FAIL;
  }
  /*
   * Concoct the address according to
   * the number of parts specified.
   */
  switch (pp - parts + 1) {

    case 0:
      return CODE_PARSE_FAIL;       /* initial nondigit */

    case 1:             /* a -- 32 bits */
      break;

    case 2:             /* a.b -- 8.24 bits */
      if (val > 0xffffffUL) {
        return CODE_PARSE_FAIL;
      }
      if (parts[0] > 0xff) {
        return CODE_PARSE_FAIL;
      }
      val |= parts[0] << 24;
      break;

    case 3:             /* a.b.c -- 8.8.16 bits */
      if (val > 0xffff) {
        return CODE_PARSE_FAIL;
      }
      if ((parts[0] > 0xff) || (parts[1] > 0xff)) {
        return CODE_PARSE_FAIL;
      }
      val |= (parts[0] << 24) | (parts[1] << 16);
      break;

    case 4:             /* a.b.c.d -- 8.8.8.8 bits */
      if (val > 0xff) {
        return CODE_PARSE_FAIL;
      }
      if ((parts[0] > 0xff) || (parts[1] > 0xff) || (parts[2] > 0xff)) {
        return CODE_PARSE_FAIL;
      }
      val |= (parts[0] << 24) | (parts[1] << 16) | (parts[2] << 8);
      break;
    default:
        return error(CODE_PARSE_FAIL, "unable to parse ip string: %s", ip_str.text);
  }
  if (addr) {
    *addr = ip_htonl(val);
  }
  return CODE_SUCCESS;
}


static ipv4_addr_str_t __ip_addr_print_buf;

char *ip_addr_print(ipv4_addr_t *addr) {
    ip_addr_print_to(addr, __ip_addr_print_buf);
    return __ip_addr_print_buf;
}

int ip_addr_print_to(ipv4_addr_t *addr, ipv4_addr_str_t str) {
    unsigned char *bytes = (uint8_t *)addr;
    return snprintf(str, IP4ADDR_STRLEN_MAX, "%u.%u.%u.%u", bytes[0], bytes[1], bytes[2], bytes[3]);
}



void ipv4_conn_init(ipv4_conn_t *self, ipv4_binding_t *local_binding) {
    self->local_binding = local_binding;
    self->local_port = 0;
    self->remote_addr = 0;
    self->remote_port = 0;
    self->state = IP_CONN_STATE_DISCONNECTED;
}

void ipv4_conn_connect_to(ipv4_conn_t *self, net_port_t local_port, ipv4_addr_t remote_addr, net_port_t remote_port) {
    self->local_port = local_port;
    self->remote_addr = remote_addr;
    self->remote_port = remote_port;
    self->state = IP_CONN_STATE_CONNECTED;
}

void ipv4_conn_disconnect(ipv4_conn_t *self) {
    self->local_port = NET_PORT_EMPTY;
    self->remote_addr = IP_ADDR_EMPTY;
    self->remote_port = NET_PORT_EMPTY;
    self->state = IP_CONN_STATE_DISCONNECTED;
}

bool ipv4_conn_is_connected(ipv4_conn_t *self) {
    if (self->state == IP_CONN_STATE_CONNECTED) {
        if (self->local_port > 0 && self->remote_addr > 0 && self->remote_port > 0) {
            return true;
        } else {
            error(CODE_INVALID_STATE, "ipv4_conn_is_connected: connection state is CONNECTED, but no remote connection settings are set");
            self->state = IP_CONN_STATE_DISCONNECTED;
            return false;
        }
    } else {
        return false;
    }
}

net_port_t net_port_for_scheme(net_scheme_t scheme) {
    switch (scheme) {
        case NET_SCHEME_HTTP:
            return 80;
        case NET_SCHEME_HTTPS:
            return 443;
        default:
            return 0;
    }
}

#endif
