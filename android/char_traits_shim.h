// libc++ 19 (the NDK 28 and later) removed the generic std::char_traits, which Ogre's OgreUTFString.h needs for strings of
// 16 and 32 bit characters. These are the specializations it relies on. The build script includes this file from the
// installed OgreUTFString.h.
#ifndef VGEARS_CHAR_TRAITS_SHIM_H
#define VGEARS_CHAR_TRAITS_SHIM_H

#include <cstddef>
#include <cstring>
#include <string>

#if defined(_LIBCPP_VERSION) && _LIBCPP_VERSION >= 190000
namespace std{
    namespace vgears_detail{
        template<typename C, typename I> struct char_traits_generic{
            typedef C char_type;
            typedef I int_type;
            typedef streamoff off_type;
            typedef streampos pos_type;
            typedef mbstate_t state_type;
            static void assign(char_type& a, const char_type& b) noexcept{a = b;}
            static bool eq(char_type a, char_type b) noexcept{return a == b;}
            static bool lt(char_type a, char_type b) noexcept{return a < b;}
            static int compare(const char_type* a, const char_type* b, size_t n){
                for (; n; -- n, ++ a, ++ b){
                    if (lt(*a, *b)) return -1;
                    if (lt(*b, *a)) return 1;
                }
                return 0;
            }
            static size_t length(const char_type* s){
                size_t n = 0;
                while (!eq(s[n], char_type())) ++ n;
                return n;
            }
            static const char_type* find(const char_type* s, size_t n, const char_type& c){
                for (; n; -- n, ++ s) if (eq(*s, c)) return s;
                return nullptr;
            }
            static char_type* move(char_type* d, const char_type* s, size_t n){
                return n == 0 ? d : static_cast<char_type*>(memmove(d, s, n * sizeof(char_type)));
            }
            static char_type* copy(char_type* d, const char_type* s, size_t n){
                return n == 0 ? d : static_cast<char_type*>(memcpy(d, s, n * sizeof(char_type)));
            }
            static char_type* assign(char_type* d, size_t n, char_type c){
                for (size_t i = 0; i < n; i ++) d[i] = c;
                return d;
            }
            static int_type not_eof(int_type c) noexcept{return eq_int_type(c, eof()) ? ~eof() : c;}
            static char_type to_char_type(int_type c) noexcept{return static_cast<char_type>(c);}
            static int_type to_int_type(char_type c) noexcept{return static_cast<int_type>(c);}
            static bool eq_int_type(int_type a, int_type b) noexcept{return a == b;}
            static int_type eof() noexcept{return static_cast<int_type>(-1);}
        };
    }
    template<> struct char_traits<unsigned short> : vgears_detail::char_traits_generic<unsigned short, int>{};
    template<> struct char_traits<unsigned int> : vgears_detail::char_traits_generic<unsigned int, long long>{};
}
#endif

#endif
