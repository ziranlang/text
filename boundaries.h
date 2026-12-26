/* UAX 29 and UAX 14. A compact sequence omits ignored marks but retains original
 * offsets. */
typedef struct {
  unsigned p, f;
  uint32_t c;
  size_t at;
} UItem;

enum { U_GRAPHEME, U_WORD, U_SENTENCE, U_LINE };

static inline int u_grapheme(const UItem *v, size_t i, unsigned ri) {
  unsigned a = v[i - 1].p, b = v[i].p;
  if (a == g_CR && b == g_LF) {
    return 0;
  }
  if ((a >= g_CR && a <= g_Control) || (b >= g_CR && b <= g_Control)) {
    return 1;
  }
  if (a == g_L && (b == g_L || b == g_V || b == g_LV || b == g_LVT)) {
    return 0;
  }
  if ((a == g_LV || a == g_V) && (b == g_V || b == g_T)) {
    return 0;
  }
  if ((a == g_LVT || a == g_T) && b == g_T) {
    return 0;
  }
  if (b == g_Extend || b == g_ZWJ || b == g_SpacingMark || a == g_Prepend) {
    return 0;
  }
  if ((v[i].f >> 6) == 1) {
    size_t j = i;
    int link = 0;
    while (j && (v[j - 1].f >> 6) >= 2) {
      link |= (v[--j].f >> 6) == 2;
    }
    if (link && j && (v[j - 1].f >> 6) == 1) {
      return 0;
    }
  }
  if (a == g_ZWJ && (v[i].f & 32)) {
    size_t j = i - 1;
    while (j && v[j - 1].p == g_Extend) {
      j--;
    }
    if (j && (v[j - 1].f & 32)) {
      return 0;
    }
  }
  return !(b == g_Regional_Indicator && (ri & 1));
}

static inline int u_letter(unsigned p) {
  return p == w_ALetter || p == w_Hebrew_Letter;
}

static inline int u_mid(unsigned p) {
  return p == w_MidNumLet || p == w_Single_Quote;
}

static inline int u_word(const UItem *v, size_t i, unsigned ri) {
  unsigned a = v[i - 1].p, b = v[i].p, x = v[i - 2].p, y = v[i + 1].p;
  if (a == w_CR && b == w_LF) {
    return 0;
  }
  if ((a >= w_CR && a <= w_Newline) || (b >= w_CR && b <= w_Newline)) {
    return 1;
  }
  if (a == w_WSegSpace && b == a && v[i].at == v[i - 1].at + 1) {
    return 0;
  }
  if (u_letter(a) && u_letter(b)) {
    return 0;
  }
  if (u_letter(a) && (u_mid(b) || b == w_MidLetter) && u_letter(y)) {
    return 0;
  }
  if (u_letter(x) && (u_mid(a) || a == w_MidLetter) && u_letter(b)) {
    return 0;
  }
  if (a == w_Hebrew_Letter &&
      (b == w_Single_Quote || (b == w_Double_Quote && y == a))) {
    return 0;
  }
  if (x == w_Hebrew_Letter && a == w_Double_Quote && b == x) {
    return 0;
  }
  if ((a == w_Numeric && (b == a || u_letter(b))) || (u_letter(a) && b == w_Numeric)) {
    return 0;
  }
  if (a == w_Numeric && (u_mid(b) || b == w_MidNum) && y == a) {
    return 0;
  }
  if (x == w_Numeric && (u_mid(a) || a == w_MidNum) && b == x) {
    return 0;
  }
  if (a == w_Katakana && b == a) {
    return 0;
  }
  if (b == w_ExtendNumLet &&
      (u_letter(a) || a == w_Numeric || a == w_Katakana || a == b)) {
    return 0;
  }
  if (a == w_ExtendNumLet && (u_letter(b) || b == w_Numeric || b == w_Katakana)) {
    return 0;
  }
  return !(b == w_Regional_Indicator && (ri & 1));
}

static inline int u_sep(unsigned p) {
  return p == s_CR || p == s_LF || p == s_Sep;
}

static inline int u_term(unsigned p) {
  return p == s_ATerm || p == s_STerm;
}

static inline int u_sentence(const UItem *v, size_t i) {
  unsigned a = v[i - 1].p, b = v[i].p, x = v[i - 2].p;
  if (a == s_CR && b == s_LF) {
    return 0;
  }
  if (u_sep(a)) {
    return 1;
  }
  if (a == s_ATerm &&
      (b == s_Numeric || ((x == s_Upper || x == s_Lower) && b == s_Upper))) {
    return 0;
  }
  size_t j = i;
  while (v[j - 1].p == s_Sp) {
    j--;
  }
  size_t space = j;
  while (v[j - 1].p == s_Close) {
    j--;
  }
  unsigned t = v[j - 1].p;
  if (!u_term(t)) {
    return 0;
  }
  if (t == s_ATerm) {
    for (size_t k = i; v[k].c != UINT32_MAX; k++) {
      unsigned p = v[k].p;
      if (p == s_Lower) {
        return 0;
      }
      if (p == s_Upper || p == s_OLetter || u_sep(p) || u_term(p)) {
        break;
      }
    }
  }
  return !(b == s_SContinue || u_term(b) || (space == i && b == s_Close) || b == s_Sp ||
           u_sep(b));
}

static inline int u_hard(unsigned p) {
  return p == l_BK || p == l_CR || p == l_LF || p == l_NL;
}

static inline int u_alpha(unsigned p) {
  return p == l_AL || p == l_HL;
}

static inline int u_money(unsigned p) {
  return p == l_PR || p == l_PO;
}

static inline int u_korean(unsigned p) {
  return p == l_JL || p == l_JV || p == l_JT || p == l_H2 || p == l_H3;
}

static inline int u_aksara(UItem item) {
  return item.p == l_AK || item.p == l_AS || item.c == 0x25cc;
}

static inline int u_line(const UItem *v, size_t i, unsigned ri) {
  unsigned a = v[i - 1].p, b = v[i].p, x = v[i - 2].p, y = v[i + 1].p;
  if (a == l_CR && b == l_LF) {
    return 0;
  }
  if (u_hard(a)) {
    return 1;
  }
  if (u_hard(b) || b == l_SP || b == l_ZW) {
    return 0;
  }
  size_t j = i;
  while (v[j - 1].p == l_SP) {
    j--;
  }
  unsigned left = v[j - 1].p, before = v[j - 2].p;
  if (left == l_ZW) {
    return 1;
  }
  if (a == l_WJ || b == l_WJ || a == l_GL ||
      (b == l_GL && a != l_SP && a != l_BA && a != l_HY && a != l_HH)) {
    return 0;
  }
  if (b == l_CL || b == l_CP || b == l_EX || b == l_SY || left == l_OP) {
    return 0;
  }
  if (left == l_QU && (v[j - 1].f & 2) &&
      (!before || u_hard(before) || before == l_OP || before == l_QU ||
       before == l_GL || before == l_SP || before == l_ZW)) {
    return 0;
  }
  if (b == l_QU && (v[i].f & 4) &&
      (!y || y == l_SP || y == l_GL || y == l_WJ || y == l_CL || y == l_QU ||
       y == l_CP || y == l_EX || y == l_IS || y == l_SY || u_hard(y) || y == l_ZW)) {
    return 0;
  }
  if (a == l_SP && b == l_IS && y == l_NU) {
    return 1;
  }
  if (b == l_IS || ((left == l_CL || left == l_CP) && b == l_NS) ||
      (left == l_B2 && b == l_B2)) {
    return 0;
  }
  if (a == l_SP) {
    return 1;
  }
  if (b == l_QU && (!(v[i].f & 2) || !(v[i - 1].f & 16) || !(v[i + 1].f & 16))) {
    return 0;
  }
  if (a == l_QU && (!(v[i - 1].f & 4) || !(v[i].f & 16) || !(v[i - 2].f & 16))) {
    return 0;
  }
  if (a == l_CB || b == l_CB) {
    return 1;
  }
  if ((a == l_HY || a == l_HH) &&
      ((u_alpha(b) &&
        (!x || u_hard(x) || x == l_SP || x == l_ZW || x == l_CB || x == l_GL)) ||
       (x == l_HL && b != l_HL))) {
    return 0;
  }
  if (b == l_BA || b == l_HH || b == l_HY || b == l_NS || a == l_BB ||
      (a == l_SY && b == l_HL) || b == l_IN) {
    return 0;
  }
  if ((u_alpha(a) && (b == l_NU || u_money(b) || u_alpha(b))) ||
      ((a == l_NU || u_money(a) || a == l_IS) && u_alpha(b))) {
    return 0;
  }
  if ((a == l_PR && (b == l_ID || b == l_EB || b == l_EM)) ||
      ((a == l_ID || a == l_EB || a == l_EM) && b == l_PO)) {
    return 0;
  }
  if (u_money(b) || b == l_NU) {
    j = i;
    if (u_money(b) && (a == l_CL || a == l_CP)) {
      j--;
    }
    while (v[j - 1].p == l_SY || v[j - 1].p == l_IS) {
      j--;
    }
    if (v[j - 1].p == l_NU) {
      return 0;
    }
  }
  if (u_money(a) && b == l_OP && (y == l_NU || (y == l_IS && v[i + 2].p == l_NU))) {
    return 0;
  }
  if ((u_money(a) || a == l_HY || a == l_IS) && b == l_NU) {
    return 0;
  }
  if (a == l_JL && (b == l_JL || b == l_JV || b == l_H2 || b == l_H3)) {
    return 0;
  }
  if ((a == l_JV || a == l_H2) && (b == l_JV || b == l_JT)) {
    return 0;
  }
  if ((a == l_JT || a == l_H3) && b == l_JT) {
    return 0;
  }
  if ((u_korean(a) && b == l_PO) || (a == l_PR && u_korean(b))) {
    return 0;
  }
  if ((a == l_AP && u_aksara(v[i])) ||
      (u_aksara(v[i - 1]) &&
       (b == l_VF || b == l_VI || (u_aksara(v[i]) && y == l_VF))) ||
      (u_aksara(v[i - 2]) && a == l_VI && (b == l_AK || v[i].c == 0x25cc))) {
    return 0;
  }
  if ((u_alpha(a) || a == l_NU) && b == l_OP && !(v[i].f & 16)) {
    return 0;
  }
  if (a == l_CP && !(v[i - 1].f & 16) && (u_alpha(b) || b == l_NU)) {
    return 0;
  }
  if (b == l_RI && (ri & 1)) {
    return 0;
  }
  return !(b == l_EM && (a == l_EB || (v[i - 1].f & 33) == 32));
}

/* Returns one byte per boundary, including the end. */
static inline int zx_unicode_breaks(const uint32_t *s, size_t n, int mode,
                                    unsigned char *out) {
  if (n > SIZE_MAX / sizeof(UItem) - 4) {
    return 0;
  }
  UItem *v = calloc(n + 4, sizeof *v);
  if (!v) {
    return 0;
  }
  size_t k = 2;
  for (size_t i = 0; i < n; i++) {
    uint32_t c = s[i];
    unsigned f = PROP(flags, c), a = v[k - 1].p,
             p = mode == U_LINE       ? PROP(l, c)
                 : mode == U_GRAPHEME ? PROP(g, c)
                 : mode == U_WORD     ? PROP(w, c)
                                      : PROP(s, c);
    out[i] = 0;
    if (mode == U_WORD && (p == w_Extend || p == w_Format || p == w_ZWJ) && i &&
        !(a >= w_CR && a <= w_Newline)) {
      continue;
    }
    if (mode == U_SENTENCE && (p == s_Extend || p == s_Format) && i && !u_sep(a)) {
      continue;
    }
    if (mode == U_LINE) {
      if (p == l_AI || p == l_SG || p == l_XX || !p) {
        p = l_AL;
      }
      if (p == l_CJ) {
        p = l_NS;
      }
      if (p == l_SA) {
        p = (f & 8) ? l_CM : l_AL;
      }
      if (p == l_CM || p == l_ZWJ) {
        if (i && !u_hard(a) && a != l_SP && a != l_ZW) {
          continue;
        }
        p = l_AL;
      }
    }
    v[k++] = (UItem){p, f, c, i};
  }
  v[k].c = UINT32_MAX;
  unsigned ri = 0;
  for (size_t i = 3; i < k; i++) {
    size_t pos = v[i].at;
    unsigned a = v[i - 1].p;
    ri = a == (unsigned)(mode == U_LINE   ? l_RI
                         : mode == U_WORD ? w_Regional_Indicator
                                          : g_Regional_Indicator)
             ? ri + 1
             : 0;
    if (mode == U_WORD && s[pos - 1] == 0x200d && (v[i].f & 32)) {
      continue;
    }
    if (mode == U_LINE && s[pos - 1] == 0x200d) {
      continue;
    }
    out[pos] = mode == U_GRAPHEME   ? u_grapheme(v, i, ri)
               : mode == U_WORD     ? u_word(v, i, ri)
               : mode == U_SENTENCE ? u_sentence(v, i)
                                    : u_line(v, i, ri);
  }
  out[0] = mode != U_LINE;
  out[n] = 1;
  free(v);
  return 1;
}
