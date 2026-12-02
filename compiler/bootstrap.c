#include "ran_runtime.h"
#include <math.h>
#include <stdlib.h>
#include <string.h>
#define r_sin(x) sin(x)
#define r_cos(x) cos(x)
#define r_sqrt(x) sqrt(x)
#define r_abs_f64(x) fabs(x)
#define r_atan2(y,x) atan2(y,x)
#define r_rand() rn_random_f64()
static double rn_bootstrap_fdiv(double left, double right) {
if (right != 0.0) return left / right;
if (isnan(left) || left == 0.0) return NAN;
if ((signbit(left) != 0) != (signbit(right) != 0)) return -INFINITY;
return INFINITY;
}
static void rn_bootstrap_release_slot(rn_i64_array **slot) { rn_array_free_owned(*slot); *slot = NULL; }
#define r_alloc_array(n) rn_array_alloc(n)
#define r_free(a) rn_bootstrap_release_slot(&(a))
#define r_array_len(a) _Generic((a), rn_frozen_i64: rn_frozen_len, default: rn_array_len)(a)
#define r_unicode_class(c) rn_unicode_class(c)
#define r_text_byte_len(s) rn_text_byte_len(s)
#define r_text_copy_bytes(a,i,s) rn_text_copy_bytes(a,i,s,0)
#define r_read_bytes_into(p,a) rn_read_bytes_into(p,a,0)
#define r_write_bytes(p,a,n) rn_write_bytes(p,a,n,0)
#define r_read_source_into(p,n,a,i) rn_read_source_into(p,n,a,i,0)
#define r_read_project_into(e,m,p,n,a,i) rn_read_project_into(e,m,p,n,a,i,0)
#define r_argument_into(i,a) rn_argument_into(i,a,0)
#define r_source_parent_length(p,n) rn_source_parent_length(p,n,0)
#define r_now_ms() rn_now_ms()
#define r_elapsed_ms(t) rn_elapsed_ms(t)
#define r_delta_seconds(t) rn_delta_seconds(t)
#ifdef __APPLE__
#define RN_FFI_LABEL(s) "_" s
#else
#define RN_FFI_LABEL(s) s
#endif
static void rn_refs_4(rn_i64_array **value, int hold) {
if (hold) rn_array_retain(*value); else rn_array_release(*value);
}
static rn_i64_array *rn_hold_4(rn_i64_array *value) { rn_refs_4(&value, 1); return value; }
static void rn_set_4(rn_i64_array **slot, rn_i64_array *value) {
value = rn_hold_4(value); rn_refs_4(slot, 0); *slot = value;
}
struct rn_enum_2 { int64_t tag; union {
struct { int64_t f0; int64_t f1; int64_t f2; } v1;
} data; };
struct rn_t_17 {
int64_t r_field_0;
int64_t r_field_1;
int64_t r_field_2;
int64_t r_field_3;
};
struct rn_t_17 rn_v_0;
rn_i64_array *rn_v_1;
rn_i64_array *rn_v_2;
rn_i64_array *rn_v_3;
rn_i64_array *rn_v_4;
rn_i64_array *rn_v_5;
rn_i64_array *rn_v_6;
int64_t rn_v_7;
int64_t rn_v_8;
int64_t rn_v_9;
int64_t rn_v_10;
int64_t rn_v_11;
int64_t rn_v_12;
int64_t rn_v_13;
rn_i64_array *rn_v_14;
rn_i64_array *rn_v_15;
int64_t rn_v_16;
int64_t rn_v_17;
int64_t rn_v_18;
int64_t rn_v_19;
int64_t rn_v_20;
int64_t rn_v_21;
rn_i64_array *rn_v_22;
rn_i64_array *rn_v_23;
rn_i64_array *rn_v_24;
int64_t rn_v_25;
int64_t rn_v_26;
rn_i64_array *rn_v_27;
rn_i64_array *rn_v_28;
rn_i64_array *rn_v_29;
rn_i64_array *rn_v_30;
int64_t rn_v_31;
int64_t rn_v_32;
int64_t rn_v_33;
int64_t rn_v_34;
int64_t rn_v_35;
int64_t rn_v_36;
int64_t rn_v_37;
int64_t rn_v_38;
int64_t rn_v_39;
int64_t rn_v_40;
int64_t rn_v_41;
rn_i64_array *rn_v_42;
int64_t rn_v_43;
int64_t rn_v_44;
int64_t rn_v_45;
int64_t rn_v_46;
int64_t rn_v_47;
int64_t rn_v_48;
int64_t rn_v_49;
int64_t rn_v_50;
int64_t rn_v_51;
int64_t rn_v_52;
rn_i64_array *rn_v_53;
rn_i64_array *rn_v_54;
rn_i64_array *rn_v_55;
rn_i64_array *rn_v_56;
int64_t rn_v_57;
int64_t rn_v_58;
int64_t rn_v_59;
rn_i64_array *rn_v_60;
rn_i64_array *rn_v_61;
rn_i64_array *rn_v_62;
int64_t rn_v_63;
rn_i64_array *rn_v_64;
rn_i64_array *rn_v_65;
rn_i64_array *rn_v_66;
rn_i64_array *rn_v_67;
int64_t rn_v_68;
int64_t rn_v_69;
rn_i64_array *rn_v_70;
int64_t rn_v_71;
int64_t rn_v_72;
int64_t rn_v_73;
rn_i64_array *rn_v_74;
int64_t rn_v_75;
int64_t rn_v_76;
int64_t rn_v_77;
rn_i64_array *rn_v_78;
rn_i64_array *rn_v_79;
rn_i64_array *rn_v_80;
int64_t rn_v_81;
int64_t rn_v_82;
int64_t rn_v_83;
int64_t rn_v_84;
static void rn_fn_1(int64_t rn_v_85, int64_t rn_v_86);
static void rn_fn_2(int64_t rn_v_85);
static int64_t rn_fn_3(int64_t rn_v_85);
static int64_t rn_fn_4(int64_t rn_v_85);
static int64_t rn_fn_5(int64_t rn_v_85);
static void rn_fn_6(void);
static int64_t rn_fn_7(int64_t rn_v_85, int64_t rn_v_86, int64_t rn_v_87);
static void rn_fn_8(void);
static int64_t rn_fn_9(int64_t rn_v_85);
static int64_t rn_fn_10(int64_t rn_v_85, int64_t rn_v_86);
static int64_t rn_fn_11(int64_t rn_v_85, int64_t rn_v_86);
static void rn_fn_12(void);
static int64_t rn_fn_13(const char *rn_v_85);
static int64_t rn_fn_14(const char *rn_v_85);
static int64_t rn_fn_15(int64_t rn_v_85);
static void rn_fn_16(int64_t rn_v_85);
static void rn_fn_17(const char *rn_v_85);
static void rn_fn_18(void);
static void rn_fn_19(int64_t rn_v_85, int64_t rn_v_86);
static void rn_fn_20(int64_t rn_v_85, int64_t rn_v_86);
static void rn_fn_21(int64_t rn_v_85, const char *rn_v_86);
static void rn_fn_22(void);
static void rn_fn_23(int64_t rn_v_85, int64_t rn_v_86);
static void rn_fn_24(int64_t rn_v_85);
static void rn_fn_25(int64_t rn_v_85);
static int64_t rn_fn_26(int64_t rn_v_85, int64_t rn_v_86, int64_t rn_v_87, int64_t rn_v_88);
static int64_t rn_fn_27(int64_t rn_v_85, int64_t rn_v_86);
static int64_t rn_fn_28(int64_t rn_v_85, int64_t rn_v_86, int64_t rn_v_87, int64_t rn_v_88, int64_t rn_v_89);
static void rn_fn_29(int64_t rn_v_85);
static void rn_fn_30(int64_t rn_v_85);
static void rn_fn_31(int64_t rn_v_85);
static int64_t rn_fn_32(int64_t rn_v_85, int64_t rn_v_86);
static int64_t rn_fn_33(int64_t rn_v_85, int64_t rn_v_86, int64_t rn_v_87);
static int64_t rn_fn_34(int64_t rn_v_85);
static int64_t rn_fn_35(int64_t rn_v_85);
static int64_t rn_fn_36(void);
static int64_t rn_fn_37(int64_t rn_v_85);
static int64_t rn_fn_38(int64_t rn_v_85, int64_t rn_v_86);
static int64_t rn_fn_39(int64_t rn_v_85);
static void rn_fn_40(int64_t rn_v_85, int64_t rn_v_86, int64_t rn_v_87);
static int64_t rn_fn_41(int64_t rn_v_85);
static void rn_fn_42(int64_t rn_v_85);
static int64_t rn_fn_43(int64_t rn_v_85, int64_t rn_v_86);
static void rn_fn_44(int64_t rn_v_85, int64_t rn_v_86);
static int64_t rn_fn_45(int64_t rn_v_85, int64_t rn_v_86, int64_t rn_v_87, int64_t rn_v_88);
static int64_t rn_fn_46(int64_t rn_v_85, int64_t rn_v_86);
static int64_t rn_fn_47(int64_t rn_v_85, int64_t rn_v_86, int64_t rn_v_87, int64_t rn_v_88);
static void rn_fn_48(int64_t rn_v_85);
static void rn_fn_49(int64_t rn_v_85, int64_t rn_v_86);
static int64_t rn_fn_50(int64_t rn_v_85);
static void rn_fn_51(int64_t rn_v_85, int64_t rn_v_86);
static int64_t rn_fn_52(int64_t rn_v_85, int64_t rn_v_86);
static int64_t rn_fn_53(int64_t rn_v_85, int64_t rn_v_86, int64_t rn_v_87, int64_t rn_v_88);
static int64_t rn_fn_54(int64_t rn_v_85);
static int64_t rn_fn_55(int64_t rn_v_85);
static void rn_fn_56(int64_t rn_v_85);
static void rn_fn_57(int64_t rn_v_85);
static void rn_fn_58(int64_t rn_v_85);
static int64_t rn_fn_59(int64_t rn_v_85, int64_t rn_v_86, int64_t rn_v_87);
static void rn_fn_60(void);
static int64_t rn_fn_61(void);
static void rn_fn_62(int64_t rn_v_85);
static void rn_fn_63(int64_t rn_v_85);
static void rn_fn_64(int64_t rn_v_85);
static void rn_fn_65(int64_t rn_v_85);
static void rn_fn_66(int64_t rn_v_85);
static void rn_fn_67(void);
static void rn_fn_68(int64_t rn_v_85, int64_t rn_v_86, int64_t rn_v_87);
static void rn_fn_69(int64_t rn_v_85);
static void rn_fn_70(int64_t rn_v_85, int64_t rn_v_86);
static void rn_fn_71(int64_t rn_v_85, int64_t rn_v_86);
static void rn_fn_72(int64_t rn_v_85);
static void rn_fn_73(int64_t rn_v_85, int64_t rn_v_86);
static void rn_fn_74(int64_t rn_v_85, int64_t rn_v_86);
static int64_t rn_fn_75(int64_t rn_v_85);
static int64_t rn_fn_76(int64_t rn_v_85);
static void rn_fn_77(int64_t rn_v_85);
static void rn_fn_78(int64_t rn_v_85, int64_t rn_v_86, int64_t rn_v_87, int64_t rn_v_88, int64_t rn_v_89);
static void rn_fn_79(int64_t rn_v_85, int64_t rn_v_86, int64_t rn_v_87, int64_t rn_v_88);
static void rn_fn_80(int64_t rn_v_85, int64_t rn_v_86, int64_t rn_v_87, int64_t rn_v_88);
static void rn_fn_81(int64_t rn_v_85, int64_t rn_v_86, int64_t rn_v_87);
static int64_t rn_fn_82(int64_t rn_v_85);
static int64_t rn_fn_83(int64_t rn_v_85, int64_t rn_v_86, int64_t rn_v_87, int64_t rn_v_88);
static void rn_fn_84(int64_t rn_v_85);
static void rn_fn_85(int64_t rn_v_85, int64_t rn_v_86);
static int64_t rn_fn_86(int64_t rn_v_85, int64_t rn_v_86);
static void rn_fn_87(int64_t rn_v_85, int64_t rn_v_86);
static void rn_fn_88(int64_t rn_v_85, int64_t rn_v_86);
static void rn_fn_89(int64_t rn_v_85);
static void rn_fn_90(int64_t rn_v_85);
static int64_t rn_fn_91(int64_t rn_v_85);
static void rn_fn_92(int64_t rn_v_85, int64_t rn_v_86);
static void rn_fn_93(int64_t rn_v_85, int64_t rn_v_86, int64_t rn_v_87, int64_t rn_v_88, int64_t rn_v_89);
static int64_t rn_fn_94(int64_t rn_v_85, int64_t rn_v_86);
static void rn_fn_95(int64_t rn_v_85);
static void rn_fn_96(void);
static void rn_fn_97(void);
static void rn_fn_98(int64_t rn_v_85);
static void rn_fn_99(int64_t rn_v_85);
static void rn_fn_100(int64_t rn_v_85);
static void rn_fn_101(int64_t rn_v_85);
static void rn_fn_102(int64_t rn_v_85);
static void rn_fn_103(int64_t rn_v_85);
static void rn_fn_104(int64_t rn_v_85);
static void rn_fn_105(int64_t rn_v_85);
static void rn_fn_106(int64_t rn_v_85, int64_t rn_v_86);
static void rn_fn_107(int64_t rn_v_85);
static void rn_fn_108(int64_t rn_v_85);
static void rn_fn_109(int64_t rn_v_85);
static void rn_fn_110(int64_t rn_v_85);
static int64_t rn_fn_111(void);
static void rn_fn_112(int64_t rn_v_85, int64_t rn_v_86);
static void rn_fn_113(int64_t rn_v_85);
static void rn_fn_114(int64_t rn_v_85, int64_t rn_v_86, int64_t rn_v_87);
static void rn_fn_115(int64_t rn_v_85, int64_t rn_v_86);
static void rn_fn_116(int64_t rn_v_85, int64_t rn_v_86, int64_t rn_v_87);
static void rn_fn_117(int64_t rn_v_85, int64_t rn_v_86);
static void rn_fn_118(int64_t rn_v_85);
static void rn_fn_119(int64_t rn_v_85);
static void rn_fn_120(int64_t rn_v_85);
static void rn_fn_121(int64_t rn_v_85);
static void rn_fn_122(int64_t rn_v_85, int64_t rn_v_86);
static int64_t rn_fn_123(int64_t rn_v_85, int64_t rn_v_86);
static int64_t rn_fn_124(rn_i64_array *rn_v_85, int64_t rn_v_86, int64_t rn_v_87);
static int64_t rn_fn_125(int64_t rn_v_85);
static int64_t rn_fn_126(int64_t rn_v_85, int64_t rn_v_86, int64_t rn_v_87);
static int64_t rn_fn_127(int64_t rn_v_85);
static void rn_fn_128(int64_t rn_v_85, int64_t rn_v_86, int64_t rn_v_87);
static void rn_fn_129(int64_t rn_v_85);
static void rn_fn_130(int64_t rn_v_85);
static void rn_fn_131(int64_t rn_v_85);
static void rn_fn_132(void);
static void rn_fn_133(void);
static void rn_fn_134(void);
static int64_t rn_fn_135(void);
static void rn_fn_136(void);
static void rn_fn_1(int64_t rn_v_85, int64_t rn_v_86) {
int64_t rn_e_0;
int64_t rn_e_1;
if ((_Bool)(((rn_e_0 = rn_v_17), (rn_e_1 = INT64_C(0)), rn_e_0 == rn_e_1))) {
rn_v_17 = rn_v_85;
rn_v_18 = rn_v_86;
rn_v_13 = rn_v_12;
}
rn_v_0.r_field_3 = INT64_C(0);
}
static void rn_fn_2(int64_t rn_v_85) {
int64_t rn_e_0;
int64_t rn_e_1;
((rn_e_0 = rn_v_85), (rn_e_1 = rn_v_0.r_field_2), rn_fn_1(rn_e_0, rn_e_1));
}
static int64_t rn_fn_3(int64_t rn_v_85) {
int64_t rn_e_0;
int64_t rn_e_1;
if ((_Bool)(((rn_e_0 = rn_v_85), (rn_e_1 = rn_v_0.r_field_0), rn_e_0 >= rn_e_1))) {
return INT64_C(0);
}
return rn_array_get(rn_v_1, rn_v_85);
rn_missing_return("bootstrap function");
return 0;
}
static int64_t rn_fn_4(int64_t rn_v_85) {
int64_t rn_e_0;
int64_t rn_e_1;
int64_t rn_e_2;
int64_t rn_e_3;
return (((rn_e_0 = rn_v_85), (rn_e_1 = INT64_C(48)), rn_e_0 >= rn_e_1) && ((rn_e_2 = rn_v_85), (rn_e_3 = INT64_C(57)), rn_e_2 <= rn_e_3));
rn_missing_return("bootstrap function");
return 0;
}
static int64_t rn_fn_5(int64_t rn_v_85) {
int64_t rn_e_0;
int64_t rn_e_1;
int64_t rn_e_2;
int64_t rn_e_3;
int64_t rn_e_4;
int64_t rn_e_5;
int64_t rn_e_6;
int64_t rn_e_7;
int64_t rn_e_8;
int64_t rn_e_9;
return ((((((rn_e_0 = rn_v_85), (rn_e_1 = INT64_C(65)), rn_e_0 >= rn_e_1) && ((rn_e_2 = rn_v_85), (rn_e_3 = INT64_C(90)), rn_e_2 <= rn_e_3))) || ((((rn_e_4 = rn_v_85), (rn_e_5 = INT64_C(97)), rn_e_4 >= rn_e_5) && ((rn_e_6 = rn_v_85), (rn_e_7 = INT64_C(122)), rn_e_6 <= rn_e_7)))) || ((rn_e_8 = rn_v_85), (rn_e_9 = INT64_C(95)), rn_e_8 == rn_e_9));
rn_missing_return("bootstrap function");
return 0;
}
static void rn_fn_6(void) {
int64_t rn_e_0;
int64_t rn_e_1;
int64_t rn_e_2;
int64_t rn_e_3;
while ((_Bool)(((rn_e_0 = rn_v_0.r_field_1), (rn_e_1 = rn_v_0.r_field_0), rn_e_0 < rn_e_1))) {
int64_t rn_v_85 = rn_fn_3(rn_v_0.r_field_1);
int64_t rn_v_86 = rn_fn_4(rn_v_85);
if ((_Bool)((!rn_v_86))) {
break;
}
rn_v_0.r_field_1 = ((rn_e_2 = rn_v_0.r_field_1), (rn_e_3 = INT64_C(1)), rn_i64_add(rn_e_2, rn_e_3));
}
}
static int64_t rn_fn_7(int64_t rn_v_85, int64_t rn_v_86, int64_t rn_v_87) {
int64_t rn_e_0;
int64_t rn_e_1;
int64_t rn_e_2;
int64_t rn_e_3;
int64_t rn_e_4;
int64_t rn_e_5;
int64_t rn_e_6;
int64_t rn_e_7;
int64_t rn_e_8;
int64_t rn_e_9;
int64_t rn_e_10;
int64_t rn_e_11;
int64_t rn_e_12;
int64_t rn_e_13;
int64_t rn_e_14;
int64_t rn_e_15;
int64_t rn_e_16;
int64_t rn_e_17;
int64_t rn_e_18;
int64_t rn_e_19;
int64_t rn_e_20;
int64_t rn_e_21;
rn_i64_array *rn_e_22;
int64_t rn_e_23;
const char *rn_e_24;
int64_t rn_e_25;
int64_t rn_e_26;
int64_t rn_e_27;
int64_t rn_e_28;
int64_t rn_e_29;
int64_t rn_e_30;
int64_t rn_e_31;
int64_t rn_e_32;
int64_t rn_e_33;
int64_t rn_e_34;
int64_t rn_e_35;
int64_t rn_e_36;
int64_t rn_e_37;
int64_t rn_e_38;
int64_t rn_e_39;
int64_t rn_e_40;
int64_t rn_e_41;
int64_t rn_e_42;
int64_t rn_v_88 = INT64_C(0);
rn_v_88 = rn_v_0.r_field_2;
while ((_Bool)((((rn_e_0 = rn_v_88), (rn_e_1 = rn_v_86), rn_e_0 < rn_e_1) && ((((rn_e_2 = rn_array_get(rn_v_1, rn_v_88)), (rn_e_3 = INT64_C(48)), rn_e_2 == rn_e_3) || ((rn_e_4 = rn_array_get(rn_v_1, rn_v_88)), (rn_e_5 = INT64_C(46)), rn_e_4 == rn_e_5)))))) {
rn_v_88 = ((rn_e_6 = rn_v_88), (rn_e_7 = INT64_C(1)), rn_i64_add(rn_e_6, rn_e_7));
}
if ((_Bool)(((rn_e_8 = rn_v_88), (rn_e_9 = rn_v_86), rn_e_8 == rn_e_9))) {
return 1;
}
int64_t rn_v_89 = ((rn_e_10 = rn_v_85), (rn_e_11 = rn_v_88), rn_i64_sub(rn_e_10, rn_e_11));
if ((_Bool)(((rn_e_12 = rn_v_88), (rn_e_13 = rn_v_85), rn_e_12 < rn_e_13))) {
rn_v_89 = ((rn_e_14 = rn_v_89), (rn_e_15 = INT64_C(1)), rn_i64_sub(rn_e_14, rn_e_15));
}
rn_v_89 = ((rn_e_16 = rn_v_89), (rn_e_17 = rn_v_87), rn_i64_add(rn_e_16, rn_e_17));
if ((_Bool)(((rn_e_18 = rn_v_89), (rn_e_19 = INT64_C(308)), rn_e_18 < rn_e_19))) {
return 1;
}
if ((_Bool)(((rn_e_20 = rn_v_89), (rn_e_21 = INT64_C(308)), rn_e_20 > rn_e_21))) {
return 0;
}
int64_t rn_v_90 = ((rn_e_22 = rn_v_15), (rn_e_23 = INT64_C(0)), (rn_e_24 = "179769313486231580793728971405303415079934132710037826936173778980444968292764750946649017977587207096330286416692887910946555547851940402630657488671505820681908902000708383676273854845817711531764475730270069855571366959622842914819860834936475292719074168444365510704342711559699508093042880177904174497792"), r_text_copy_bytes(rn_e_22, rn_e_23, rn_e_24));
int64_t rn_v_91 = INT64_C(0);
while ((_Bool)(((rn_e_25 = rn_v_91), (rn_e_26 = rn_v_90), rn_e_25 < rn_e_26))) {
if ((_Bool)((((rn_e_27 = rn_v_88), (rn_e_28 = rn_v_86), rn_e_27 < rn_e_28) && ((rn_e_29 = rn_array_get(rn_v_1, rn_v_88)), (rn_e_30 = INT64_C(46)), rn_e_29 == rn_e_30)))) {
rn_v_88 = ((rn_e_31 = rn_v_88), (rn_e_32 = INT64_C(1)), rn_i64_add(rn_e_31, rn_e_32));
}
int64_t rn_v_92 = INT64_C(48);
if ((_Bool)(((rn_e_33 = rn_v_88), (rn_e_34 = rn_v_86), rn_e_33 < rn_e_34))) {
rn_v_92 = rn_array_get(rn_v_1, rn_v_88);
rn_v_88 = ((rn_e_35 = rn_v_88), (rn_e_36 = INT64_C(1)), rn_i64_add(rn_e_35, rn_e_36));
}
if ((_Bool)(((rn_e_37 = rn_v_92), (rn_e_38 = rn_array_get(rn_v_15, rn_v_91)), rn_e_37 != rn_e_38))) {
return ((rn_e_39 = rn_v_92), (rn_e_40 = rn_array_get(rn_v_15, rn_v_91)), rn_e_39 < rn_e_40);
}
rn_v_91 = ((rn_e_41 = rn_v_91), (rn_e_42 = INT64_C(1)), rn_i64_add(rn_e_41, rn_e_42));
}
return 0;
rn_missing_return("bootstrap function");
return 0;
}
static void rn_fn_8(void) {
int64_t rn_e_0;
int64_t rn_e_1;
int64_t rn_e_2;
int64_t rn_e_3;
int64_t rn_e_4;
int64_t rn_e_5;
int64_t rn_e_6;
int64_t rn_e_7;
int64_t rn_e_8;
int64_t rn_e_9;
int64_t rn_e_10;
int64_t rn_e_11;
int64_t rn_e_12;
int64_t rn_e_13;
int64_t rn_e_14;
int64_t rn_e_15;
int64_t rn_e_16;
int64_t rn_e_17;
int64_t rn_e_18;
int64_t rn_e_19;
int64_t rn_e_20;
int64_t rn_e_21;
int64_t rn_e_22;
int64_t rn_e_23;
int64_t rn_e_24;
int64_t rn_e_25;
int64_t rn_e_26;
int64_t rn_e_27;
int64_t rn_e_28;
int64_t rn_e_29;
int64_t rn_e_30;
int64_t rn_e_31;
int64_t rn_e_32;
int64_t rn_e_33;
int64_t rn_e_34;
int64_t rn_e_35;
int64_t rn_e_36;
int64_t rn_e_37;
int64_t rn_e_38;
int64_t rn_e_39;
int64_t rn_e_40;
int64_t rn_e_41;
int64_t rn_e_42;
int64_t rn_e_43;
int64_t rn_e_44;
int64_t rn_e_45;
int64_t rn_e_46;
int64_t rn_e_47;
int64_t rn_e_48;
int64_t rn_e_49;
int64_t rn_e_50;
int64_t rn_e_51;
int64_t rn_e_52;
int64_t rn_e_53;
int64_t rn_e_54;
int64_t rn_e_55;
int64_t rn_e_56;
int64_t rn_e_57;
int64_t rn_e_58;
rn_fn_6();
int64_t rn_v_85 = rn_v_0.r_field_1;
int64_t rn_v_86 = rn_fn_3(rn_v_0.r_field_1);
int64_t rn_v_87 = rn_fn_3(((rn_e_0 = rn_v_0.r_field_1), (rn_e_1 = INT64_C(1)), rn_i64_add(rn_e_0, rn_e_1)));
int64_t rn_v_88 = rn_fn_4(rn_v_87);
int64_t rn_v_89 = (((rn_e_2 = rn_v_86), (rn_e_3 = INT64_C(46)), rn_e_2 == rn_e_3) && rn_v_88);
if ((_Bool)(rn_v_89)) {
rn_v_0.r_field_1 = ((rn_e_4 = rn_v_0.r_field_1), (rn_e_5 = INT64_C(1)), rn_i64_add(rn_e_4, rn_e_5));
rn_fn_6();
}
int64_t rn_v_90 = rn_v_0.r_field_1;
int64_t rn_v_91 = rn_fn_3(rn_v_0.r_field_1);
int64_t rn_v_92 = (((rn_e_6 = rn_v_91), (rn_e_7 = INT64_C(69)), rn_e_6 == rn_e_7) || ((rn_e_8 = rn_v_91), (rn_e_9 = INT64_C(101)), rn_e_8 == rn_e_9));
if ((_Bool)((rn_v_89 || rn_v_92))) {
rn_v_0.r_field_3 = INT64_C(269);
int64_t rn_v_93 = INT64_C(0);
if ((_Bool)(rn_v_92)) {
rn_v_0.r_field_1 = ((rn_e_10 = rn_v_0.r_field_1), (rn_e_11 = INT64_C(1)), rn_i64_add(rn_e_10, rn_e_11));
int64_t rn_v_94 = rn_fn_3(rn_v_0.r_field_1);
if ((_Bool)((((rn_e_12 = rn_v_94), (rn_e_13 = INT64_C(43)), rn_e_12 == rn_e_13) || ((rn_e_14 = rn_v_94), (rn_e_15 = INT64_C(45)), rn_e_14 == rn_e_15)))) {
rn_v_0.r_field_1 = ((rn_e_16 = rn_v_0.r_field_1), (rn_e_17 = INT64_C(1)), rn_i64_add(rn_e_16, rn_e_17));
}
int64_t rn_v_95 = rn_v_0.r_field_1;
rn_fn_6();
if ((_Bool)(((rn_e_18 = rn_v_0.r_field_1), (rn_e_19 = rn_v_95), rn_e_18 == rn_e_19))) {
rn_fn_2(INT64_C(1));
return;
}
int64_t rn_v_96 = INT64_C(0);
rn_v_96 = rn_v_95;
while ((_Bool)((((rn_e_20 = rn_v_96), (rn_e_21 = rn_v_0.r_field_1), rn_e_20 < rn_e_21) && ((rn_e_22 = rn_v_93), (rn_e_23 = INT64_C(1000000)), rn_e_22 <= rn_e_23)))) {
rn_v_93 = ((rn_e_26 = ((rn_e_24 = rn_v_93), (rn_e_25 = INT64_C(10)), rn_i64_mul(rn_e_24, rn_e_25))), (rn_e_27 = (((rn_e_28 = rn_array_get(rn_v_1, rn_v_96)), (rn_e_29 = INT64_C(48)), rn_i64_sub(rn_e_28, rn_e_29)))), rn_i64_add(rn_e_26, rn_e_27));
rn_v_96 = ((rn_e_30 = rn_v_96), (rn_e_31 = INT64_C(1)), rn_i64_add(rn_e_30, rn_e_31));
}
if ((_Bool)(((rn_e_32 = rn_v_94), (rn_e_33 = INT64_C(45)), rn_e_32 == rn_e_33))) {
rn_v_93 = rn_i64_neg(rn_v_93);
}
}
int64_t rn_v_94 = ((rn_e_34 = rn_v_85), (rn_e_35 = rn_v_90), (rn_e_36 = rn_v_93), rn_fn_7(rn_e_34, rn_e_35, rn_e_36));
if ((_Bool)((!rn_v_94))) {
rn_fn_2(INT64_C(1));
}
}
else {
rn_v_0.r_field_3 = INT64_C(257);
if ((_Bool)((((rn_e_37 = rn_array_get(rn_v_1, rn_v_0.r_field_2)), (rn_e_38 = INT64_C(48)), rn_e_37 == rn_e_38) && ((rn_e_41 = ((rn_e_39 = rn_v_0.r_field_1), (rn_e_40 = rn_v_0.r_field_2), rn_i64_sub(rn_e_39, rn_e_40))), (rn_e_42 = INT64_C(1)), rn_e_41 != rn_e_42)))) {
rn_fn_2(INT64_C(1));
return;
}
int64_t rn_v_93 = INT64_C(0);
int64_t rn_v_94 = INT64_C(0);
rn_v_94 = rn_v_0.r_field_2;
while ((_Bool)(((rn_e_43 = rn_v_94), (rn_e_44 = rn_v_0.r_field_1), rn_e_43 < rn_e_44))) {
int64_t rn_v_95 = rn_array_get(rn_v_1, rn_v_94);
if ((_Bool)((((rn_e_45 = rn_v_93), (rn_e_46 = INT64_C(922337203685477580)), rn_e_45 > rn_e_46) || ((((rn_e_47 = rn_v_93), (rn_e_48 = INT64_C(922337203685477580)), rn_e_47 == rn_e_48) && ((rn_e_49 = rn_v_95), (rn_e_50 = INT64_C(55)), rn_e_49 > rn_e_50)))))) {
rn_fn_2(INT64_C(1));
return;
}
rn_v_93 = ((rn_e_53 = ((rn_e_51 = rn_v_93), (rn_e_52 = INT64_C(10)), rn_i64_mul(rn_e_51, rn_e_52))), (rn_e_54 = (((rn_e_55 = rn_v_95), (rn_e_56 = INT64_C(48)), rn_i64_sub(rn_e_55, rn_e_56)))), rn_i64_add(rn_e_53, rn_e_54));
rn_v_94 = ((rn_e_57 = rn_v_94), (rn_e_58 = INT64_C(1)), rn_i64_add(rn_e_57, rn_e_58));
}
}
}
static int64_t rn_fn_9(int64_t rn_v_85) {
int64_t rn_e_0;
int64_t rn_e_1;
int64_t rn_e_2;
int64_t rn_e_3;
int64_t rn_e_4;
int64_t rn_e_5;
int64_t rn_e_6;
int64_t rn_e_7;
int64_t rn_e_8;
int64_t rn_e_9;
int64_t rn_e_10;
int64_t rn_e_11;
int64_t rn_e_12;
int64_t rn_e_13;
if ((_Bool)(((rn_e_0 = rn_v_85), (rn_e_1 = INT64_C(128)), rn_e_0 < rn_e_1))) {
return INT64_C(1);
}
if ((_Bool)((((rn_e_2 = rn_v_85), (rn_e_3 = INT64_C(194)), rn_e_2 >= rn_e_3) && ((rn_e_4 = rn_v_85), (rn_e_5 = INT64_C(223)), rn_e_4 <= rn_e_5)))) {
return INT64_C(2);
}
if ((_Bool)((((rn_e_6 = rn_v_85), (rn_e_7 = INT64_C(224)), rn_e_6 >= rn_e_7) && ((rn_e_8 = rn_v_85), (rn_e_9 = INT64_C(239)), rn_e_8 <= rn_e_9)))) {
return INT64_C(3);
}
if ((_Bool)((((rn_e_10 = rn_v_85), (rn_e_11 = INT64_C(240)), rn_e_10 >= rn_e_11) && ((rn_e_12 = rn_v_85), (rn_e_13 = INT64_C(244)), rn_e_12 <= rn_e_13)))) {
return INT64_C(4);
}
return INT64_C(0);
rn_missing_return("bootstrap function");
return 0;
}
static int64_t rn_fn_10(int64_t rn_v_85, int64_t rn_v_86) {
int64_t rn_e_0;
int64_t rn_e_1;
int64_t rn_e_2;
int64_t rn_e_3;
int64_t rn_e_4;
int64_t rn_e_5;
int64_t rn_e_6;
int64_t rn_e_7;
int64_t rn_e_8;
int64_t rn_e_9;
int64_t rn_e_10;
int64_t rn_e_11;
int64_t rn_e_12;
int64_t rn_e_13;
int64_t rn_e_14;
int64_t rn_e_15;
int64_t rn_e_16;
int64_t rn_e_17;
int64_t rn_e_18;
int64_t rn_e_19;
int64_t rn_e_20;
int64_t rn_e_21;
int64_t rn_e_22;
int64_t rn_e_23;
int64_t rn_e_24;
int64_t rn_e_25;
int64_t rn_e_26;
int64_t rn_e_27;
int64_t rn_e_28;
int64_t rn_e_29;
int64_t rn_e_30;
int64_t rn_e_31;
int64_t rn_e_32;
int64_t rn_e_33;
int64_t rn_e_34;
int64_t rn_e_35;
int64_t rn_e_36;
int64_t rn_e_37;
int64_t rn_e_38;
int64_t rn_e_39;
int64_t rn_e_40;
int64_t rn_e_41;
int64_t rn_e_42;
int64_t rn_e_43;
int64_t rn_e_44;
int64_t rn_e_45;
int64_t rn_e_46;
int64_t rn_e_47;
int64_t rn_v_87 = rn_fn_9(rn_v_86);
if ((_Bool)(((rn_e_0 = rn_v_87), (rn_e_1 = INT64_C(1)), rn_e_0 == rn_e_1))) {
return rn_v_86;
}
if ((_Bool)((((rn_e_2 = rn_v_87), (rn_e_3 = INT64_C(0)), rn_e_2 == rn_e_3) || ((rn_e_6 = ((rn_e_4 = rn_v_85), (rn_e_5 = rn_v_87), rn_i64_add(rn_e_4, rn_e_5))), (rn_e_7 = rn_v_0.r_field_0), rn_e_6 > rn_e_7)))) {
((rn_e_8 = INT64_C(1)), (rn_e_9 = rn_v_85), rn_fn_1(rn_e_8, rn_e_9));
return rn_i64_neg(INT64_C(1));
}
int64_t rn_v_88 = ((rn_e_10 = rn_v_86), (rn_e_11 = INT64_C(240)), rn_i64_sub(rn_e_10, rn_e_11));
int64_t rn_v_89 = INT64_C(65536);
if ((_Bool)(((rn_e_12 = rn_v_87), (rn_e_13 = INT64_C(2)), rn_e_12 == rn_e_13))) {
rn_v_88 = ((rn_e_14 = rn_v_86), (rn_e_15 = INT64_C(192)), rn_i64_sub(rn_e_14, rn_e_15));
rn_v_89 = INT64_C(128);
}
if ((_Bool)(((rn_e_16 = rn_v_87), (rn_e_17 = INT64_C(3)), rn_e_16 == rn_e_17))) {
rn_v_88 = ((rn_e_18 = rn_v_86), (rn_e_19 = INT64_C(224)), rn_i64_sub(rn_e_18, rn_e_19));
rn_v_89 = INT64_C(2048);
}
int64_t rn_v_90 = INT64_C(1);
while ((_Bool)(((rn_e_20 = rn_v_90), (rn_e_21 = rn_v_87), rn_e_20 < rn_e_21))) {
int64_t rn_v_91 = rn_array_get(rn_v_1, ((rn_e_22 = rn_v_85), (rn_e_23 = rn_v_90), rn_i64_add(rn_e_22, rn_e_23)));
if ((_Bool)((((rn_e_24 = rn_v_91), (rn_e_25 = INT64_C(128)), rn_e_24 < rn_e_25) || ((rn_e_26 = rn_v_91), (rn_e_27 = INT64_C(191)), rn_e_26 > rn_e_27)))) {
((rn_e_28 = INT64_C(1)), (rn_e_29 = rn_v_85), rn_fn_1(rn_e_28, rn_e_29));
return rn_i64_neg(INT64_C(1));
}
rn_v_88 = ((rn_e_34 = ((rn_e_32 = ((rn_e_30 = rn_v_88), (rn_e_31 = INT64_C(64)), rn_i64_mul(rn_e_30, rn_e_31))), (rn_e_33 = rn_v_91), rn_i64_add(rn_e_32, rn_e_33))), (rn_e_35 = INT64_C(128)), rn_i64_sub(rn_e_34, rn_e_35));
rn_v_90 = ((rn_e_36 = rn_v_90), (rn_e_37 = INT64_C(1)), rn_i64_add(rn_e_36, rn_e_37));
}
if ((_Bool)(((((rn_e_38 = rn_v_88), (rn_e_39 = rn_v_89), rn_e_38 < rn_e_39) || ((rn_e_40 = rn_v_88), (rn_e_41 = INT64_C(1114111)), rn_e_40 > rn_e_41)) || ((((rn_e_42 = rn_v_88), (rn_e_43 = INT64_C(55296)), rn_e_42 >= rn_e_43) && ((rn_e_44 = rn_v_88), (rn_e_45 = INT64_C(57343)), rn_e_44 <= rn_e_45)))))) {
((rn_e_46 = INT64_C(1)), (rn_e_47 = rn_v_85), rn_fn_1(rn_e_46, rn_e_47));
return rn_i64_neg(INT64_C(1));
}
return rn_v_88;
rn_missing_return("bootstrap function");
return 0;
}
static int64_t rn_fn_11(int64_t rn_v_85, int64_t rn_v_86) {
int64_t rn_e_0;
int64_t rn_e_1;
int64_t rn_e_2;
int64_t rn_e_3;
int64_t rn_e_4;
int64_t rn_e_5;
int64_t rn_e_6;
int64_t rn_e_7;
int64_t rn_e_8;
int64_t rn_e_9;
if ((_Bool)(((rn_e_0 = rn_v_86), (rn_e_1 = INT64_C(128)), rn_e_0 < rn_e_1))) {
int64_t rn_v_87 = rn_fn_5(rn_v_86);
if ((_Bool)(rn_v_87)) {
return INT64_C(1);
}
int64_t rn_v_88 = rn_fn_4(rn_v_86);
if ((_Bool)(rn_v_88)) {
return INT64_C(2);
}
if ((_Bool)((((rn_e_2 = rn_v_86), (rn_e_3 = INT64_C(32)), rn_e_2 == rn_e_3) || ((((rn_e_4 = rn_v_86), (rn_e_5 = INT64_C(9)), rn_e_4 >= rn_e_5) && ((rn_e_6 = rn_v_86), (rn_e_7 = INT64_C(13)), rn_e_6 <= rn_e_7)))))) {
return INT64_C(3);
}
return INT64_C(0);
}
int64_t rn_v_87 = ((rn_e_8 = rn_v_85), (rn_e_9 = rn_v_86), rn_fn_10(rn_e_8, rn_e_9));
return r_unicode_class(rn_v_87);
rn_missing_return("bootstrap function");
return 0;
}
static void rn_fn_12(void) {
int64_t rn_e_0;
int64_t rn_e_1;
int64_t rn_e_2;
int64_t rn_e_3;
int64_t rn_e_4;
int64_t rn_e_5;
int64_t rn_e_6;
int64_t rn_e_7;
int64_t rn_e_8;
int64_t rn_e_9;
int64_t rn_e_10;
int64_t rn_e_11;
int64_t rn_e_12;
int64_t rn_e_13;
int64_t rn_e_14;
int64_t rn_e_15;
int64_t rn_e_16;
int64_t rn_e_17;
int64_t rn_e_18;
int64_t rn_e_19;
int64_t rn_e_20;
int64_t rn_e_21;
int64_t rn_e_22;
int64_t rn_e_23;
int64_t rn_e_24;
int64_t rn_e_25;
int64_t rn_e_26;
int64_t rn_e_27;
int64_t rn_e_28;
int64_t rn_e_29;
int64_t rn_e_30;
int64_t rn_e_31;
int64_t rn_e_32;
int64_t rn_e_33;
int64_t rn_e_34;
int64_t rn_e_35;
int64_t rn_e_36;
int64_t rn_e_37;
int64_t rn_e_38;
int64_t rn_e_39;
int64_t rn_e_40;
int64_t rn_e_41;
int64_t rn_e_42;
int64_t rn_e_43;
int64_t rn_e_44;
int64_t rn_e_45;
int64_t rn_e_46;
int64_t rn_e_47;
int64_t rn_e_48;
int64_t rn_e_49;
int64_t rn_e_50;
int64_t rn_e_51;
int64_t rn_e_52;
int64_t rn_e_53;
int64_t rn_e_54;
int64_t rn_e_55;
int64_t rn_e_56;
int64_t rn_e_57;
int64_t rn_e_58;
int64_t rn_e_59;
int64_t rn_e_60;
int64_t rn_e_61;
int64_t rn_e_62;
int64_t rn_e_63;
int64_t rn_e_64;
int64_t rn_e_65;
int64_t rn_e_66;
int64_t rn_e_67;
int64_t rn_e_68;
int64_t rn_e_69;
int64_t rn_e_70;
int64_t rn_e_71;
int64_t rn_e_72;
int64_t rn_e_73;
int64_t rn_e_74;
int64_t rn_e_75;
int64_t rn_e_76;
int64_t rn_e_77;
int64_t rn_e_78;
int64_t rn_e_79;
int64_t rn_e_80;
int64_t rn_e_81;
int64_t rn_e_82;
int64_t rn_e_83;
int64_t rn_e_84;
int64_t rn_e_85;
int64_t rn_e_86;
int64_t rn_e_87;
int64_t rn_e_88;
int64_t rn_e_89;
int64_t rn_e_90;
int64_t rn_e_91;
int64_t rn_e_92;
int64_t rn_e_93;
int64_t rn_e_94;
int64_t rn_e_95;
int64_t rn_e_96;
int64_t rn_e_97;
int64_t rn_e_98;
int64_t rn_e_99;
int64_t rn_e_100;
int64_t rn_e_101;
int64_t rn_e_102;
int64_t rn_e_103;
int64_t rn_e_104;
int64_t rn_e_105;
int64_t rn_e_106;
int64_t rn_e_107;
int64_t rn_e_108;
int64_t rn_e_109;
int64_t rn_e_110;
int64_t rn_e_111;
int64_t rn_e_112;
int64_t rn_e_113;
int64_t rn_e_114;
int64_t rn_e_115;
int64_t rn_e_116;
int64_t rn_e_117;
int64_t rn_e_118;
int64_t rn_e_119;
int64_t rn_e_120;
int64_t rn_e_121;
int64_t rn_e_122;
int64_t rn_e_123;
int64_t rn_e_124;
int64_t rn_e_125;
int64_t rn_e_126;
int64_t rn_e_127;
int64_t rn_e_128;
int64_t rn_e_129;
int64_t rn_e_130;
int64_t rn_e_131;
int64_t rn_e_132;
int64_t rn_e_133;
int64_t rn_e_134;
int64_t rn_e_135;
int64_t rn_e_136;
int64_t rn_e_137;
int64_t rn_e_138;
int64_t rn_e_139;
int64_t rn_e_140;
int64_t rn_e_141;
int64_t rn_e_142;
int64_t rn_e_143;
int64_t rn_e_144;
int64_t rn_e_145;
int64_t rn_e_146;
int64_t rn_e_147;
int64_t rn_e_148;
int64_t rn_e_149;
int64_t rn_e_150;
int64_t rn_e_151;
int64_t rn_e_152;
int64_t rn_e_153;
int64_t rn_e_154;
int64_t rn_e_155;
int64_t rn_e_156;
int64_t rn_e_157;
int64_t rn_e_158;
int64_t rn_e_159;
int64_t rn_e_160;
int64_t rn_e_161;
int64_t rn_e_162;
int64_t rn_e_163;
int64_t rn_e_164;
int64_t rn_e_165;
int64_t rn_e_166;
int64_t rn_e_167;
int64_t rn_e_168;
int64_t rn_e_169;
int64_t rn_e_170;
int64_t rn_e_171;
int64_t rn_e_172;
int64_t rn_e_173;
int64_t rn_e_174;
int64_t rn_e_175;
int64_t rn_e_176;
int64_t rn_e_177;
int64_t rn_e_178;
int64_t rn_e_179;
int64_t rn_e_180;
int64_t rn_e_181;
rn_v_0.r_field_3 = INT64_C(0);
if ((_Bool)(((rn_e_0 = rn_v_17), (rn_e_1 = INT64_C(0)), rn_e_0 != rn_e_1))) {
return;
}
int64_t rn_v_85 = INT64_C(0);
int64_t rn_v_86 = INT64_C(0);
int64_t rn_v_87 = INT64_C(0);
while ((_Bool)((((rn_e_2 = rn_v_0.r_field_1), (rn_e_3 = rn_v_0.r_field_0), rn_e_2 < rn_e_3) && ((rn_e_4 = rn_v_17), (rn_e_5 = INT64_C(0)), rn_e_4 == rn_e_5)))) {
rn_v_85 = rn_fn_3(rn_v_0.r_field_1);
rn_v_86 = rn_fn_3(((rn_e_6 = rn_v_0.r_field_1), (rn_e_7 = INT64_C(1)), rn_i64_add(rn_e_6, rn_e_7)));
rn_v_87 = ((rn_e_8 = rn_v_0.r_field_1), (rn_e_9 = rn_v_85), rn_fn_11(rn_e_8, rn_e_9));
if ((_Bool)(((rn_e_10 = rn_v_87), (rn_e_11 = INT64_C(3)), rn_e_10 == rn_e_11))) {
rn_v_0.r_field_1 = ((rn_e_12 = rn_v_0.r_field_1), (rn_e_13 = rn_fn_9(rn_v_85)), rn_i64_add(rn_e_12, rn_e_13));
}
else if ((_Bool)((((rn_e_14 = rn_v_85), (rn_e_15 = INT64_C(47)), rn_e_14 == rn_e_15) && ((rn_e_16 = rn_v_86), (rn_e_17 = INT64_C(47)), rn_e_16 == rn_e_17)))) {
rn_v_0.r_field_1 = ((rn_e_18 = rn_v_0.r_field_1), (rn_e_19 = INT64_C(2)), rn_i64_add(rn_e_18, rn_e_19));
while ((_Bool)(((((rn_e_20 = rn_v_0.r_field_1), (rn_e_21 = rn_v_0.r_field_0), rn_e_20 < rn_e_21) && ((rn_e_22 = rn_array_get(rn_v_1, rn_v_0.r_field_1)), (rn_e_23 = INT64_C(10)), rn_e_22 != rn_e_23)) && ((rn_e_24 = rn_v_17), (rn_e_25 = INT64_C(0)), rn_e_24 == rn_e_25)))) {
int64_t rn_v_88 = rn_array_get(rn_v_1, rn_v_0.r_field_1);
int64_t rn_v_89 = ((rn_e_26 = rn_v_0.r_field_1), (rn_e_27 = rn_v_88), rn_fn_10(rn_e_26, rn_e_27));
rn_v_0.r_field_1 = ((rn_e_28 = rn_v_0.r_field_1), (rn_e_29 = rn_fn_9(rn_v_88)), rn_i64_add(rn_e_28, rn_e_29));
}
}
else {
break;
}
}
if ((_Bool)(((rn_e_30 = rn_v_17), (rn_e_31 = INT64_C(0)), rn_e_30 != rn_e_31))) {
return;
}
rn_v_0.r_field_2 = rn_v_0.r_field_1;
if ((_Bool)(((rn_e_32 = rn_v_0.r_field_1), (rn_e_33 = rn_v_0.r_field_0), rn_e_32 == rn_e_33))) {
return;
}
rn_v_0.r_field_1 = ((rn_e_34 = rn_v_0.r_field_1), (rn_e_35 = rn_fn_9(rn_v_85)), rn_i64_add(rn_e_34, rn_e_35));
if ((_Bool)(((rn_e_36 = rn_v_87), (rn_e_37 = INT64_C(1)), rn_e_36 == rn_e_37))) {
rn_v_0.r_field_3 = INT64_C(256);
while ((_Bool)(((rn_e_38 = rn_v_0.r_field_1), (rn_e_39 = rn_v_0.r_field_0), rn_e_38 < rn_e_39))) {
rn_v_86 = rn_fn_3(rn_v_0.r_field_1);
int64_t rn_v_88 = ((rn_e_40 = rn_v_0.r_field_1), (rn_e_41 = rn_v_86), rn_fn_11(rn_e_40, rn_e_41));
if ((_Bool)((((rn_e_42 = rn_v_88), (rn_e_43 = INT64_C(1)), rn_e_42 != rn_e_43) && ((rn_e_44 = rn_v_88), (rn_e_45 = INT64_C(2)), rn_e_44 != rn_e_45)))) {
break;
}
rn_v_0.r_field_1 = ((rn_e_46 = rn_v_0.r_field_1), (rn_e_47 = rn_fn_9(rn_v_86)), rn_i64_add(rn_e_46, rn_e_47));
}
}
else if ((_Bool)((((rn_e_48 = rn_v_87), (rn_e_49 = INT64_C(2)), rn_e_48 == rn_e_49) && ((rn_e_50 = rn_v_85), (rn_e_51 = INT64_C(128)), rn_e_50 < rn_e_51)))) {
rn_fn_8();
}
else if ((_Bool)(((rn_e_52 = rn_v_85), (rn_e_53 = INT64_C(34)), rn_e_52 == rn_e_53))) {
rn_v_0.r_field_3 = INT64_C(258);
while ((_Bool)(((rn_e_54 = rn_v_0.r_field_1), (rn_e_55 = rn_v_0.r_field_0), rn_e_54 < rn_e_55))) {
rn_v_86 = rn_fn_3(rn_v_0.r_field_1);
rn_v_0.r_field_1 = ((rn_e_56 = rn_v_0.r_field_1), (rn_e_57 = INT64_C(1)), rn_i64_add(rn_e_56, rn_e_57));
if ((_Bool)(((rn_e_58 = rn_v_86), (rn_e_59 = INT64_C(34)), rn_e_58 == rn_e_59))) {
return;
}
if ((_Bool)(((rn_e_60 = rn_v_86), (rn_e_61 = INT64_C(92)), rn_e_60 == rn_e_61))) {
rn_v_86 = rn_fn_3(rn_v_0.r_field_1);
if ((_Bool)(((((((rn_e_62 = rn_v_86), (rn_e_63 = INT64_C(34)), rn_e_62 != rn_e_63) && ((rn_e_64 = rn_v_86), (rn_e_65 = INT64_C(92)), rn_e_64 != rn_e_65)) && ((rn_e_66 = rn_v_86), (rn_e_67 = INT64_C(110)), rn_e_66 != rn_e_67)) && ((rn_e_68 = rn_v_86), (rn_e_69 = INT64_C(114)), rn_e_68 != rn_e_69)) && ((rn_e_70 = rn_v_86), (rn_e_71 = INT64_C(116)), rn_e_70 != rn_e_71)))) {
rn_fn_2(INT64_C(1));
return;
}
rn_v_0.r_field_1 = ((rn_e_72 = rn_v_0.r_field_1), (rn_e_73 = INT64_C(1)), rn_i64_add(rn_e_72, rn_e_73));
}
else if ((_Bool)((((rn_e_74 = rn_v_86), (rn_e_75 = INT64_C(32)), rn_e_74 < rn_e_75) || ((rn_e_76 = rn_v_86), (rn_e_77 = INT64_C(127)), rn_e_76 == rn_e_77)))) {
rn_fn_2(INT64_C(1));
return;
}
else if ((_Bool)(((rn_e_78 = rn_v_86), (rn_e_79 = INT64_C(128)), rn_e_78 >= rn_e_79))) {
int64_t rn_v_88 = ((rn_e_80 = ((rn_e_82 = rn_v_0.r_field_1), (rn_e_83 = INT64_C(1)), rn_i64_sub(rn_e_82, rn_e_83))), (rn_e_81 = rn_v_86), rn_fn_10(rn_e_80, rn_e_81));
if ((_Bool)(((rn_e_84 = rn_v_17), (rn_e_85 = INT64_C(0)), rn_e_84 != rn_e_85))) {
return;
}
rn_v_0.r_field_1 = ((rn_e_88 = ((rn_e_86 = rn_v_0.r_field_1), (rn_e_87 = rn_fn_9(rn_v_86)), rn_i64_add(rn_e_86, rn_e_87))), (rn_e_89 = INT64_C(1)), rn_i64_sub(rn_e_88, rn_e_89));
}
}
rn_fn_2(INT64_C(1));
}
else if ((_Bool)((((rn_e_90 = rn_v_85), (rn_e_91 = INT64_C(45)), rn_e_90 == rn_e_91) && ((rn_e_92 = rn_v_86), (rn_e_93 = INT64_C(62)), rn_e_92 == rn_e_93)))) {
rn_v_0.r_field_3 = INT64_C(259);
rn_v_0.r_field_1 = ((rn_e_94 = rn_v_0.r_field_1), (rn_e_95 = INT64_C(1)), rn_i64_add(rn_e_94, rn_e_95));
}
else if ((_Bool)((((rn_e_96 = rn_v_85), (rn_e_97 = INT64_C(61)), rn_e_96 == rn_e_97) && ((rn_e_98 = rn_v_86), (rn_e_99 = INT64_C(61)), rn_e_98 == rn_e_99)))) {
rn_v_0.r_field_3 = INT64_C(260);
rn_v_0.r_field_1 = ((rn_e_100 = rn_v_0.r_field_1), (rn_e_101 = INT64_C(1)), rn_i64_add(rn_e_100, rn_e_101));
}
else if ((_Bool)((((rn_e_102 = rn_v_85), (rn_e_103 = INT64_C(33)), rn_e_102 == rn_e_103) && ((rn_e_104 = rn_v_86), (rn_e_105 = INT64_C(61)), rn_e_104 == rn_e_105)))) {
rn_v_0.r_field_3 = INT64_C(261);
rn_v_0.r_field_1 = ((rn_e_106 = rn_v_0.r_field_1), (rn_e_107 = INT64_C(1)), rn_i64_add(rn_e_106, rn_e_107));
}
else if ((_Bool)((((rn_e_108 = rn_v_85), (rn_e_109 = INT64_C(60)), rn_e_108 == rn_e_109) && ((rn_e_110 = rn_v_86), (rn_e_111 = INT64_C(61)), rn_e_110 == rn_e_111)))) {
rn_v_0.r_field_3 = INT64_C(262);
rn_v_0.r_field_1 = ((rn_e_112 = rn_v_0.r_field_1), (rn_e_113 = INT64_C(1)), rn_i64_add(rn_e_112, rn_e_113));
}
else if ((_Bool)((((rn_e_114 = rn_v_85), (rn_e_115 = INT64_C(62)), rn_e_114 == rn_e_115) && ((rn_e_116 = rn_v_86), (rn_e_117 = INT64_C(61)), rn_e_116 == rn_e_117)))) {
rn_v_0.r_field_3 = INT64_C(263);
rn_v_0.r_field_1 = ((rn_e_118 = rn_v_0.r_field_1), (rn_e_119 = INT64_C(1)), rn_i64_add(rn_e_118, rn_e_119));
}
else if ((_Bool)((((rn_e_120 = rn_v_85), (rn_e_121 = INT64_C(38)), rn_e_120 == rn_e_121) && ((rn_e_122 = rn_v_86), (rn_e_123 = INT64_C(38)), rn_e_122 == rn_e_123)))) {
rn_v_0.r_field_3 = INT64_C(264);
rn_v_0.r_field_1 = ((rn_e_124 = rn_v_0.r_field_1), (rn_e_125 = INT64_C(1)), rn_i64_add(rn_e_124, rn_e_125));
}
else if ((_Bool)((((rn_e_126 = rn_v_85), (rn_e_127 = INT64_C(124)), rn_e_126 == rn_e_127) && ((rn_e_128 = rn_v_86), (rn_e_129 = INT64_C(124)), rn_e_128 == rn_e_129)))) {
rn_v_0.r_field_3 = INT64_C(265);
rn_v_0.r_field_1 = ((rn_e_130 = rn_v_0.r_field_1), (rn_e_131 = INT64_C(1)), rn_i64_add(rn_e_130, rn_e_131));
}
else if ((_Bool)((((rn_e_132 = rn_v_85), (rn_e_133 = INT64_C(58)), rn_e_132 == rn_e_133) && ((rn_e_134 = rn_v_86), (rn_e_135 = INT64_C(58)), rn_e_134 == rn_e_135)))) {
rn_v_0.r_field_3 = INT64_C(266);
rn_v_0.r_field_1 = ((rn_e_136 = rn_v_0.r_field_1), (rn_e_137 = INT64_C(1)), rn_i64_add(rn_e_136, rn_e_137));
}
else if ((_Bool)((((rn_e_138 = rn_v_85), (rn_e_139 = INT64_C(61)), rn_e_138 == rn_e_139) && ((rn_e_140 = rn_v_86), (rn_e_141 = INT64_C(62)), rn_e_140 == rn_e_141)))) {
rn_v_0.r_field_3 = INT64_C(267);
rn_v_0.r_field_1 = ((rn_e_142 = rn_v_0.r_field_1), (rn_e_143 = INT64_C(1)), rn_i64_add(rn_e_142, rn_e_143));
}
else if ((_Bool)(((rn_e_144 = rn_v_85), (rn_e_145 = INT64_C(124)), rn_e_144 == rn_e_145))) {
rn_v_0.r_field_3 = INT64_C(268);
}
else if ((_Bool)((((((((((((((((((((rn_e_146 = rn_v_85), (rn_e_147 = INT64_C(33)), rn_e_146 == rn_e_147) || ((rn_e_148 = rn_v_85), (rn_e_149 = INT64_C(40)), rn_e_148 == rn_e_149)) || ((rn_e_150 = rn_v_85), (rn_e_151 = INT64_C(41)), rn_e_150 == rn_e_151)) || ((rn_e_152 = rn_v_85), (rn_e_153 = INT64_C(42)), rn_e_152 == rn_e_153)) || ((rn_e_154 = rn_v_85), (rn_e_155 = INT64_C(43)), rn_e_154 == rn_e_155)) || ((rn_e_156 = rn_v_85), (rn_e_157 = INT64_C(44)), rn_e_156 == rn_e_157)) || ((rn_e_158 = rn_v_85), (rn_e_159 = INT64_C(45)), rn_e_158 == rn_e_159)) || ((rn_e_160 = rn_v_85), (rn_e_161 = INT64_C(46)), rn_e_160 == rn_e_161)) || ((rn_e_162 = rn_v_85), (rn_e_163 = INT64_C(47)), rn_e_162 == rn_e_163)) || ((rn_e_164 = rn_v_85), (rn_e_165 = INT64_C(58)), rn_e_164 == rn_e_165)) || ((rn_e_166 = rn_v_85), (rn_e_167 = INT64_C(59)), rn_e_166 == rn_e_167)) || ((rn_e_168 = rn_v_85), (rn_e_169 = INT64_C(60)), rn_e_168 == rn_e_169)) || ((rn_e_170 = rn_v_85), (rn_e_171 = INT64_C(61)), rn_e_170 == rn_e_171)) || ((rn_e_172 = rn_v_85), (rn_e_173 = INT64_C(62)), rn_e_172 == rn_e_173)) || ((rn_e_174 = rn_v_85), (rn_e_175 = INT64_C(91)), rn_e_174 == rn_e_175)) || ((rn_e_176 = rn_v_85), (rn_e_177 = INT64_C(93)), rn_e_176 == rn_e_177)) || ((rn_e_178 = rn_v_85), (rn_e_179 = INT64_C(123)), rn_e_178 == rn_e_179)) || ((rn_e_180 = rn_v_85), (rn_e_181 = INT64_C(125)), rn_e_180 == rn_e_181)))) {
rn_v_0.r_field_3 = rn_v_85;
}
else {
rn_fn_2(INT64_C(1));
}
}
static int64_t rn_fn_13(const char *rn_v_85) {
int64_t rn_e_0;
int64_t rn_e_1;
int64_t rn_e_2;
int64_t rn_e_3;
rn_i64_array *rn_e_4;
int64_t rn_e_5;
const char *rn_e_6;
int64_t rn_e_7;
int64_t rn_e_8;
int64_t rn_e_9;
int64_t rn_e_10;
int64_t rn_e_11;
int64_t rn_e_12;
int64_t rn_e_13;
int64_t rn_e_14;
int64_t rn_v_86 = r_text_byte_len(rn_v_85);
if ((_Bool)(((rn_e_0 = rn_v_86), (rn_e_1 = ((rn_e_2 = rn_v_0.r_field_1), (rn_e_3 = rn_v_0.r_field_2), rn_i64_sub(rn_e_2, rn_e_3))), rn_e_0 != rn_e_1))) {
return 0;
}
int64_t rn_v_87 = ((rn_e_4 = rn_v_15), (rn_e_5 = INT64_C(0)), (rn_e_6 = rn_v_85), r_text_copy_bytes(rn_e_4, rn_e_5, rn_e_6));
int64_t rn_v_88 = INT64_C(0);
while ((_Bool)(((rn_e_7 = rn_v_88), (rn_e_8 = rn_v_87), rn_e_7 < rn_e_8))) {
if ((_Bool)(((rn_e_9 = rn_array_get(rn_v_15, rn_v_88)), (rn_e_10 = rn_array_get(rn_v_1, ((rn_e_11 = rn_v_0.r_field_2), (rn_e_12 = rn_v_88), rn_i64_add(rn_e_11, rn_e_12)))), rn_e_9 != rn_e_10))) {
return 0;
}
rn_v_88 = ((rn_e_13 = rn_v_88), (rn_e_14 = INT64_C(1)), rn_i64_add(rn_e_13, rn_e_14));
}
return 1;
rn_missing_return("bootstrap function");
return 0;
}
static int64_t rn_fn_14(const char *rn_v_85) {
int64_t rn_e_0;
int64_t rn_e_1;
if ((_Bool)(((rn_e_0 = rn_v_0.r_field_3), (rn_e_1 = INT64_C(256)), rn_e_0 != rn_e_1))) {
return 0;
}
return rn_fn_13(rn_v_85);
rn_missing_return("bootstrap function");
return 0;
}
static int64_t rn_fn_15(int64_t rn_v_85) {
int64_t rn_e_0;
int64_t rn_e_1;
if ((_Bool)(((rn_e_0 = rn_v_0.r_field_3), (rn_e_1 = rn_v_85), rn_e_0 != rn_e_1))) {
return 0;
}
rn_fn_12();
return 1;
rn_missing_return("bootstrap function");
return 0;
}
static void rn_fn_16(int64_t rn_v_85) {
int64_t rn_v_86 = rn_fn_15(rn_v_85);
if ((_Bool)((!rn_v_86))) {
rn_fn_2(INT64_C(2));
}
}
static void rn_fn_17(const char *rn_v_85) {
int64_t rn_e_0;
int64_t rn_e_1;
int64_t rn_e_2;
int64_t rn_e_3;
int64_t rn_e_4;
int64_t rn_e_5;
rn_i64_array *rn_e_6;
int64_t rn_e_7;
const char *rn_e_8;
if ((_Bool)(((rn_e_0 = rn_v_17), (rn_e_1 = INT64_C(0)), rn_e_0 != rn_e_1))) {
return;
}
int64_t rn_v_86 = r_text_byte_len(rn_v_85);
if ((_Bool)(((rn_e_4 = ((rn_e_2 = rn_v_16), (rn_e_3 = rn_v_86), rn_i64_add(rn_e_2, rn_e_3))), (rn_e_5 = INT64_C(1000000)), rn_e_4 > rn_e_5))) {
rn_fn_2(INT64_C(3));
return;
}
rn_v_16 = ((rn_e_6 = rn_v_14), (rn_e_7 = rn_v_16), (rn_e_8 = rn_v_85), r_text_copy_bytes(rn_e_6, rn_e_7, rn_e_8));
}
static void rn_fn_18(void) {
int64_t rn_e_0;
int64_t rn_e_1;
((rn_e_0 = rn_v_0.r_field_2), (rn_e_1 = rn_v_0.r_field_1), rn_fn_19(rn_e_0, rn_e_1));
}
static void rn_fn_19(int64_t rn_v_85, int64_t rn_v_86) {
int64_t rn_e_0;
int64_t rn_e_1;
int64_t rn_e_2;
int64_t rn_e_3;
int64_t rn_e_4;
int64_t rn_e_5;
int64_t rn_e_6;
int64_t rn_e_7;
int64_t rn_e_8;
int64_t rn_e_9;
int64_t rn_e_10;
int64_t rn_e_11;
int64_t rn_e_12;
int64_t rn_e_13;
if ((_Bool)(((rn_e_0 = rn_v_17), (rn_e_1 = INT64_C(0)), rn_e_0 != rn_e_1))) {
return;
}
if ((_Bool)(((rn_e_6 = ((rn_e_4 = ((rn_e_2 = rn_v_16), (rn_e_3 = rn_v_86), rn_i64_add(rn_e_2, rn_e_3))), (rn_e_5 = rn_v_85), rn_i64_sub(rn_e_4, rn_e_5))), (rn_e_7 = INT64_C(1000000)), rn_e_6 > rn_e_7))) {
rn_fn_2(INT64_C(3));
return;
}
int64_t rn_v_87 = INT64_C(0);
rn_v_87 = rn_v_85;
while ((_Bool)(((rn_e_8 = rn_v_87), (rn_e_9 = rn_v_86), rn_e_8 < rn_e_9))) {
rn_array_set(rn_v_14, rn_v_16, rn_array_get(rn_v_1, rn_v_87));
rn_v_16 = ((rn_e_10 = rn_v_16), (rn_e_11 = INT64_C(1)), rn_i64_add(rn_e_10, rn_e_11));
rn_v_87 = ((rn_e_12 = rn_v_87), (rn_e_13 = INT64_C(1)), rn_i64_add(rn_e_12, rn_e_13));
}
}
static void rn_fn_20(int64_t rn_v_85, int64_t rn_v_86) {
int64_t rn_e_0;
int64_t rn_e_1;
int64_t rn_e_2;
int64_t rn_e_3;
int64_t rn_e_4;
int64_t rn_e_5;
int64_t rn_e_6;
int64_t rn_e_7;
int64_t rn_e_8;
int64_t rn_e_9;
int64_t rn_e_10;
int64_t rn_e_11;
int64_t rn_e_12;
int64_t rn_e_13;
if ((_Bool)(((rn_e_0 = rn_v_17), (rn_e_1 = INT64_C(0)), rn_e_0 != rn_e_1))) {
return;
}
if ((_Bool)(((rn_e_4 = ((rn_e_2 = rn_v_16), (rn_e_3 = rn_v_86), rn_i64_add(rn_e_2, rn_e_3))), (rn_e_5 = INT64_C(1000000)), rn_e_4 > rn_e_5))) {
rn_fn_2(INT64_C(3));
return;
}
int64_t rn_v_87 = INT64_C(0);
rn_v_87 = rn_v_16;
while ((_Bool)(((rn_e_6 = rn_v_87), (rn_e_7 = rn_v_85), rn_e_6 > rn_e_7))) {
rn_v_87 = ((rn_e_8 = rn_v_87), (rn_e_9 = INT64_C(1)), rn_i64_sub(rn_e_8, rn_e_9));
rn_array_set(rn_v_14, ((rn_e_10 = rn_v_87), (rn_e_11 = rn_v_86), rn_i64_add(rn_e_10, rn_e_11)), rn_array_get(rn_v_14, rn_v_87));
}
rn_v_16 = ((rn_e_12 = rn_v_16), (rn_e_13 = rn_v_86), rn_i64_add(rn_e_12, rn_e_13));
}
static void rn_fn_21(int64_t rn_v_85, const char *rn_v_86) {
int64_t rn_e_0;
int64_t rn_e_1;
int64_t rn_e_2;
int64_t rn_e_3;
int64_t rn_e_4;
int64_t rn_e_5;
rn_i64_array *rn_e_6;
int64_t rn_e_7;
const char *rn_e_8;
if ((_Bool)(((rn_e_0 = rn_v_17), (rn_e_1 = INT64_C(0)), rn_e_0 != rn_e_1))) {
return;
}
int64_t rn_v_87 = r_text_byte_len(rn_v_86);
((rn_e_2 = rn_v_85), (rn_e_3 = rn_v_87), rn_fn_20(rn_e_2, rn_e_3));
if ((_Bool)(((rn_e_4 = rn_v_17), (rn_e_5 = INT64_C(0)), rn_e_4 == rn_e_5))) {
int64_t rn_v_88 = ((rn_e_6 = rn_v_14), (rn_e_7 = rn_v_85), (rn_e_8 = rn_v_86), r_text_copy_bytes(rn_e_6, rn_e_7, rn_e_8));
}
}
static void rn_fn_22(void) {
int64_t rn_e_0;
int64_t rn_e_1;
((rn_e_0 = rn_v_0.r_field_2), (rn_e_1 = rn_v_0.r_field_1), rn_fn_23(rn_e_0, rn_e_1));
}
static void rn_fn_23(int64_t rn_v_85, int64_t rn_v_86) {
int64_t rn_e_0;
int64_t rn_e_1;
int64_t rn_e_2;
int64_t rn_e_3;
int64_t rn_e_4;
int64_t rn_e_5;
int64_t rn_e_6;
int64_t rn_e_7;
int64_t rn_e_8;
int64_t rn_e_9;
int64_t rn_e_10;
int64_t rn_e_11;
int64_t rn_e_12;
int64_t rn_e_13;
int64_t rn_e_14;
int64_t rn_e_15;
int64_t rn_e_16;
int64_t rn_e_17;
int64_t rn_e_18;
int64_t rn_e_19;
int64_t rn_e_20;
int64_t rn_e_21;
int64_t rn_e_22;
int64_t rn_e_23;
int64_t rn_e_24;
int64_t rn_e_25;
int64_t rn_e_26;
int64_t rn_e_27;
int64_t rn_e_28;
int64_t rn_e_29;
int64_t rn_e_30;
int64_t rn_e_31;
int64_t rn_e_32;
int64_t rn_e_33;
int64_t rn_e_34;
int64_t rn_e_35;
int64_t rn_e_36;
int64_t rn_e_37;
int64_t rn_e_38;
int64_t rn_e_39;
int64_t rn_e_40;
int64_t rn_e_41;
int64_t rn_e_42;
int64_t rn_e_43;
int64_t rn_e_44;
int64_t rn_e_45;
int64_t rn_e_46;
int64_t rn_e_47;
int64_t rn_v_87 = INT64_C(0);
rn_v_87 = rn_v_85;
while ((_Bool)((((rn_e_0 = rn_v_87), (rn_e_1 = rn_v_86), rn_e_0 < rn_e_1) && ((rn_e_2 = rn_v_17), (rn_e_3 = INT64_C(0)), rn_e_2 == rn_e_3)))) {
int64_t rn_v_88 = rn_array_get(rn_v_1, rn_v_87);
if ((_Bool)((((rn_e_4 = rn_v_88), (rn_e_5 = INT64_C(128)), rn_e_4 >= rn_e_5) || ((rn_e_6 = rn_v_88), (rn_e_7 = INT64_C(63)), rn_e_6 == rn_e_7)))) {
if ((_Bool)(((rn_e_10 = ((rn_e_8 = rn_v_16), (rn_e_9 = INT64_C(4)), rn_i64_add(rn_e_8, rn_e_9))), (rn_e_11 = INT64_C(1000000)), rn_e_10 > rn_e_11))) {
rn_fn_2(INT64_C(3));
return;
}
rn_array_set(rn_v_14, rn_v_16, INT64_C(92));
rn_array_set(rn_v_14, ((rn_e_12 = rn_v_16), (rn_e_13 = INT64_C(1)), rn_i64_add(rn_e_12, rn_e_13)), ((rn_e_14 = INT64_C(48)), (rn_e_15 = ((rn_e_16 = rn_v_88), (rn_e_17 = INT64_C(64)), rn_i64_div(rn_e_16, rn_e_17))), rn_i64_add(rn_e_14, rn_e_15)));
rn_array_set(rn_v_14, ((rn_e_18 = rn_v_16), (rn_e_19 = INT64_C(2)), rn_i64_add(rn_e_18, rn_e_19)), ((rn_e_24 = ((rn_e_20 = INT64_C(48)), (rn_e_21 = ((rn_e_22 = rn_v_88), (rn_e_23 = INT64_C(8)), rn_i64_div(rn_e_22, rn_e_23))), rn_i64_add(rn_e_20, rn_e_21))), (rn_e_25 = ((rn_e_28 = ((rn_e_26 = rn_v_88), (rn_e_27 = INT64_C(64)), rn_i64_div(rn_e_26, rn_e_27))), (rn_e_29 = INT64_C(8)), rn_i64_mul(rn_e_28, rn_e_29))), rn_i64_sub(rn_e_24, rn_e_25)));
rn_array_set(rn_v_14, ((rn_e_30 = rn_v_16), (rn_e_31 = INT64_C(3)), rn_i64_add(rn_e_30, rn_e_31)), ((rn_e_34 = ((rn_e_32 = INT64_C(48)), (rn_e_33 = rn_v_88), rn_i64_add(rn_e_32, rn_e_33))), (rn_e_35 = ((rn_e_38 = ((rn_e_36 = rn_v_88), (rn_e_37 = INT64_C(8)), rn_i64_div(rn_e_36, rn_e_37))), (rn_e_39 = INT64_C(8)), rn_i64_mul(rn_e_38, rn_e_39))), rn_i64_sub(rn_e_34, rn_e_35)));
rn_v_16 = ((rn_e_40 = rn_v_16), (rn_e_41 = INT64_C(4)), rn_i64_add(rn_e_40, rn_e_41));
}
else {
if ((_Bool)(((rn_e_42 = rn_v_16), (rn_e_43 = INT64_C(1000000)), rn_e_42 >= rn_e_43))) {
rn_fn_2(INT64_C(3));
return;
}
rn_array_set(rn_v_14, rn_v_16, rn_v_88);
rn_v_16 = ((rn_e_44 = rn_v_16), (rn_e_45 = INT64_C(1)), rn_i64_add(rn_e_44, rn_e_45));
}
rn_v_87 = ((rn_e_46 = rn_v_87), (rn_e_47 = INT64_C(1)), rn_i64_add(rn_e_46, rn_e_47));
}
}
static void rn_fn_24(int64_t rn_v_85) {
int64_t rn_e_0;
int64_t rn_e_1;
int64_t rn_e_2;
int64_t rn_e_3;
if ((_Bool)(((rn_e_0 = rn_v_85), (rn_e_1 = INT64_C(0)), rn_e_0 > rn_e_1))) {
rn_fn_17("rn_fn_");
rn_fn_29(rn_v_85);
}
else if ((_Bool)(((rn_e_2 = rn_v_85), (rn_e_3 = INT64_C(0)), rn_e_2 < rn_e_3))) {
rn_fn_17("r_");
rn_fn_18();
}
rn_fn_12();
}
static void rn_fn_25(int64_t rn_v_85) {
rn_fn_17("r_field_");
rn_fn_29(rn_v_85);
}
static int64_t rn_fn_26(int64_t rn_v_85, int64_t rn_v_86, int64_t rn_v_87, int64_t rn_v_88) {
int64_t rn_e_0;
int64_t rn_e_1;
int64_t rn_e_2;
int64_t rn_e_3;
int64_t rn_e_4;
int64_t rn_e_5;
int64_t rn_e_6;
int64_t rn_e_7;
int64_t rn_e_8;
int64_t rn_e_9;
int64_t rn_e_10;
int64_t rn_e_11;
int64_t rn_e_12;
int64_t rn_e_13;
int64_t rn_e_14;
int64_t rn_e_15;
int64_t rn_e_16;
int64_t rn_e_17;
if ((_Bool)(((rn_e_2 = ((rn_e_0 = rn_v_86), (rn_e_1 = rn_v_85), rn_i64_sub(rn_e_0, rn_e_1))), (rn_e_3 = ((rn_e_4 = rn_v_88), (rn_e_5 = rn_v_87), rn_i64_sub(rn_e_4, rn_e_5))), rn_e_2 != rn_e_3))) {
return 0;
}
int64_t rn_v_89 = INT64_C(0);
while ((_Bool)(((rn_e_8 = ((rn_e_6 = rn_v_85), (rn_e_7 = rn_v_89), rn_i64_add(rn_e_6, rn_e_7))), (rn_e_9 = rn_v_86), rn_e_8 < rn_e_9))) {
if ((_Bool)(((rn_e_12 = rn_array_get(rn_v_1, ((rn_e_10 = rn_v_85), (rn_e_11 = rn_v_89), rn_i64_add(rn_e_10, rn_e_11)))), (rn_e_13 = rn_array_get(rn_v_1, ((rn_e_14 = rn_v_87), (rn_e_15 = rn_v_89), rn_i64_add(rn_e_14, rn_e_15)))), rn_e_12 != rn_e_13))) {
return 0;
}
rn_v_89 = ((rn_e_16 = rn_v_89), (rn_e_17 = INT64_C(1)), rn_i64_add(rn_e_16, rn_e_17));
}
return 1;
rn_missing_return("bootstrap function");
return 0;
}
static int64_t rn_fn_27(int64_t rn_v_85, int64_t rn_v_86) {
int64_t rn_e_0;
int64_t rn_e_1;
int64_t rn_e_2;
int64_t rn_e_3;
int64_t rn_e_4;
int64_t rn_e_5;
int64_t rn_e_6;
int64_t rn_e_7;
int64_t rn_e_8;
int64_t rn_e_9;
int64_t rn_e_10;
int64_t rn_e_11;
int64_t rn_v_87 = rn_v_25;
while ((_Bool)(((rn_e_0 = rn_v_87), (rn_e_1 = INT64_C(0)), rn_e_0 > rn_e_1))) {
rn_v_87 = ((rn_e_2 = rn_v_87), (rn_e_3 = INT64_C(1)), rn_i64_sub(rn_e_2, rn_e_3));
int64_t rn_v_88 = ((rn_e_4 = rn_v_87), (rn_e_5 = INT64_C(5)), rn_i64_mul(rn_e_4, rn_e_5));
int64_t rn_v_89 = ((rn_e_6 = rn_v_85), (rn_e_7 = rn_v_86), (rn_e_8 = rn_array_get(rn_v_22, rn_v_88)), (rn_e_9 = rn_array_get(rn_v_22, ((rn_e_10 = rn_v_88), (rn_e_11 = INT64_C(1)), rn_i64_add(rn_e_10, rn_e_11)))), rn_fn_26(rn_e_6, rn_e_7, rn_e_8, rn_e_9));
if ((_Bool)(rn_v_89)) {
return rn_v_87;
}
}
return rn_i64_neg(INT64_C(1));
rn_missing_return("bootstrap function");
return 0;
}
static int64_t rn_fn_28(int64_t rn_v_85, int64_t rn_v_86, int64_t rn_v_87, int64_t rn_v_88, int64_t rn_v_89) {
int64_t rn_e_0;
int64_t rn_e_1;
int64_t rn_e_2;
int64_t rn_e_3;
int64_t rn_e_4;
int64_t rn_e_5;
int64_t rn_e_6;
int64_t rn_e_7;
int64_t rn_e_8;
int64_t rn_e_9;
int64_t rn_e_10;
int64_t rn_e_11;
int64_t rn_e_12;
int64_t rn_e_13;
int64_t rn_e_14;
int64_t rn_e_15;
int64_t rn_e_16;
int64_t rn_e_17;
int64_t rn_e_18;
int64_t rn_e_19;
int64_t rn_e_20;
int64_t rn_e_21;
int64_t rn_e_22;
int64_t rn_e_23;
int64_t rn_e_24;
int64_t rn_e_25;
int64_t rn_e_26;
int64_t rn_e_27;
int64_t rn_v_90 = ((rn_e_0 = rn_v_85), (rn_e_1 = rn_v_86), rn_fn_27(rn_e_0, rn_e_1));
if ((_Bool)(((rn_e_2 = rn_v_90), (rn_e_3 = rn_v_44), rn_e_2 >= rn_e_3))) {
((rn_e_4 = INT64_C(6)), (rn_e_5 = rn_v_85), rn_fn_1(rn_e_4, rn_e_5));
return INT64_C(0);
}
if ((_Bool)(((rn_e_6 = rn_v_25), (rn_e_7 = INT64_C(2048)), rn_e_6 >= rn_e_7))) {
((rn_e_8 = INT64_C(3)), (rn_e_9 = rn_v_85), rn_fn_1(rn_e_8, rn_e_9));
return INT64_C(0);
}
int64_t rn_v_91 = rn_v_25;
int64_t rn_v_92 = ((rn_e_10 = rn_v_91), (rn_e_11 = INT64_C(5)), rn_i64_mul(rn_e_10, rn_e_11));
rn_array_set(rn_v_22, rn_v_92, rn_v_85);
rn_array_set(rn_v_22, ((rn_e_12 = rn_v_92), (rn_e_13 = INT64_C(1)), rn_i64_add(rn_e_12, rn_e_13)), rn_v_86);
rn_array_set(rn_v_22, ((rn_e_14 = rn_v_92), (rn_e_15 = INT64_C(2)), rn_i64_add(rn_e_14, rn_e_15)), rn_v_87);
rn_array_set(rn_v_22, ((rn_e_16 = rn_v_92), (rn_e_17 = INT64_C(3)), rn_i64_add(rn_e_16, rn_e_17)), INT64_C(0));
if ((_Bool)(rn_v_88)) {
rn_array_set(rn_v_22, ((rn_e_18 = rn_v_92), (rn_e_19 = INT64_C(3)), rn_i64_add(rn_e_18, rn_e_19)), INT64_C(1));
}
rn_array_set(rn_v_22, ((rn_e_20 = rn_v_92), (rn_e_21 = INT64_C(4)), rn_i64_add(rn_e_20, rn_e_21)), INT64_C(0));
rn_array_set(rn_v_64, ((rn_e_22 = rn_v_91), (rn_e_23 = INT64_C(3)), rn_i64_mul(rn_e_22, rn_e_23)), INT64_C(0));
if ((_Bool)(rn_v_89)) {
rn_array_set(rn_v_22, ((rn_e_24 = rn_v_92), (rn_e_25 = INT64_C(4)), rn_i64_add(rn_e_24, rn_e_25)), INT64_C(1));
}
rn_v_25 = ((rn_e_26 = rn_v_25), (rn_e_27 = INT64_C(1)), rn_i64_add(rn_e_26, rn_e_27));
return rn_v_91;
rn_missing_return("bootstrap function");
return 0;
}
static void rn_fn_29(int64_t rn_v_85) {
rn_i64_array *rn_e_0;
int64_t rn_e_1;
const char *rn_e_2;
int64_t rn_e_3;
int64_t rn_e_4;
int64_t rn_e_5;
int64_t rn_e_6;
int64_t rn_e_7;
int64_t rn_e_8;
int64_t rn_e_9;
int64_t rn_e_10;
int64_t rn_e_11;
int64_t rn_e_12;
int64_t rn_e_13;
int64_t rn_e_14;
int64_t rn_e_15;
int64_t rn_e_16;
int64_t rn_e_17;
int64_t rn_e_18;
int64_t rn_v_86 = ((rn_e_0 = rn_v_15), (rn_e_1 = INT64_C(0)), (rn_e_2 = "0123456789"), r_text_copy_bytes(rn_e_0, rn_e_1, rn_e_2));
int64_t rn_v_87 = ((rn_e_3 = rn_v_85), (rn_e_4 = INT64_C(10)), rn_i64_div(rn_e_3, rn_e_4));
if ((_Bool)(((rn_e_5 = rn_v_87), (rn_e_6 = INT64_C(0)), rn_e_5 != rn_e_6))) {
rn_fn_29(rn_v_87);
}
if ((_Bool)(((rn_e_7 = rn_v_16), (rn_e_8 = INT64_C(1000000)), rn_e_7 >= rn_e_8))) {
rn_fn_2(INT64_C(3));
return;
}
if ((_Bool)((((rn_e_9 = rn_v_86), (rn_e_10 = INT64_C(10)), rn_e_9 == rn_e_10) && ((rn_e_11 = rn_v_17), (rn_e_12 = INT64_C(0)), rn_e_11 == rn_e_12)))) {
rn_array_set(rn_v_14, rn_v_16, rn_array_get(rn_v_15, ((rn_e_13 = rn_v_85), (rn_e_14 = ((rn_e_15 = rn_v_87), (rn_e_16 = INT64_C(10)), rn_i64_mul(rn_e_15, rn_e_16))), rn_i64_sub(rn_e_13, rn_e_14))));
rn_v_16 = ((rn_e_17 = rn_v_16), (rn_e_18 = INT64_C(1)), rn_i64_add(rn_e_17, rn_e_18));
}
}
static void rn_fn_30(int64_t rn_v_85) {
rn_fn_17("rn_v_");
rn_fn_29(rn_v_85);
}
static void rn_fn_31(int64_t rn_v_85) {
int64_t rn_e_0;
int64_t rn_e_1;
int64_t rn_e_2;
int64_t rn_e_3;
int64_t rn_e_4;
int64_t rn_e_5;
int64_t rn_e_6;
int64_t rn_e_7;
int64_t rn_e_8;
int64_t rn_e_9;
int64_t rn_v_86 = ((rn_e_0 = rn_v_85), (rn_e_1 = INT64_C(3)), rn_i64_mul(rn_e_0, rn_e_1));
int64_t rn_v_87 = rn_array_get(rn_v_64, rn_v_86);
if ((_Bool)(((rn_e_2 = rn_v_87), (rn_e_3 = INT64_C(0)), rn_e_2 == rn_e_3))) {
rn_fn_30(rn_v_85);
}
else {
rn_fn_77(((rn_e_4 = rn_v_87), (rn_e_5 = INT64_C(1)), rn_i64_sub(rn_e_4, rn_e_5)));
rn_fn_17(".data.v");
rn_fn_29(rn_array_get(rn_v_64, ((rn_e_6 = rn_v_86), (rn_e_7 = INT64_C(1)), rn_i64_add(rn_e_6, rn_e_7))));
rn_fn_17(".f");
rn_fn_29(rn_array_get(rn_v_64, ((rn_e_8 = rn_v_86), (rn_e_9 = INT64_C(2)), rn_i64_add(rn_e_8, rn_e_9))));
}
}
static int64_t rn_fn_32(int64_t rn_v_85, int64_t rn_v_86) {
int64_t rn_e_0;
int64_t rn_e_1;
int64_t rn_e_2;
return ((rn_e_0 = INT64_C(0)), (rn_e_1 = rn_v_85), (rn_e_2 = rn_v_86), rn_fn_33(rn_e_0, rn_e_1, rn_e_2));
rn_missing_return("bootstrap function");
return 0;
}
static int64_t rn_fn_33(int64_t rn_v_85, int64_t rn_v_86, int64_t rn_v_87) {
int64_t rn_e_0;
int64_t rn_e_1;
int64_t rn_e_2;
int64_t rn_e_3;
int64_t rn_e_4;
int64_t rn_e_5;
int64_t rn_e_6;
int64_t rn_e_7;
int64_t rn_e_8;
int64_t rn_e_9;
int64_t rn_e_10;
int64_t rn_e_11;
int64_t rn_e_12;
int64_t rn_e_13;
int64_t rn_v_88 = rn_v_26;
while ((_Bool)(((rn_e_0 = rn_v_88), (rn_e_1 = INT64_C(0)), rn_e_0 > rn_e_1))) {
int64_t rn_v_89 = ((rn_e_2 = rn_v_88), (rn_e_3 = INT64_C(5)), rn_i64_mul(rn_e_2, rn_e_3));
int64_t rn_v_90 = ((rn_e_4 = rn_v_86), (rn_e_5 = rn_v_87), (rn_e_6 = rn_array_get(rn_v_23, rn_v_89)), (rn_e_7 = rn_array_get(rn_v_23, ((rn_e_8 = rn_v_89), (rn_e_9 = INT64_C(1)), rn_i64_add(rn_e_8, rn_e_9)))), rn_fn_26(rn_e_4, rn_e_5, rn_e_6, rn_e_7));
if ((_Bool)((rn_v_90 && ((rn_e_10 = rn_array_get(rn_v_28, rn_v_88)), (rn_e_11 = rn_v_85), rn_e_10 == rn_e_11)))) {
return rn_v_88;
}
rn_v_88 = ((rn_e_12 = rn_v_88), (rn_e_13 = INT64_C(1)), rn_i64_sub(rn_e_12, rn_e_13));
}
return INT64_C(0);
rn_missing_return("bootstrap function");
return 0;
}
static int64_t rn_fn_34(int64_t rn_v_85) {
int64_t rn_e_0;
int64_t rn_e_1;
int64_t rn_e_2;
int64_t rn_e_3;
int64_t rn_e_4;
int64_t rn_e_5;
return ((((rn_e_0 = rn_v_85), (rn_e_1 = INT64_C(17)), rn_e_0 >= rn_e_1) && ((rn_e_2 = rn_v_85), (rn_e_3 = INT64_C(528)), rn_e_2 <= rn_e_3)) && ((rn_e_4 = rn_array_get(rn_v_54, rn_v_85)), (rn_e_5 = INT64_C(0)), rn_e_4 != rn_e_5));
rn_missing_return("bootstrap function");
return 0;
}
static int64_t rn_fn_35(int64_t rn_v_85) {
int64_t rn_e_0;
int64_t rn_e_1;
int64_t rn_e_2;
int64_t rn_e_3;
int64_t rn_e_4;
rn_fn_16(INT64_C(266));
if ((_Bool)(((rn_e_0 = rn_v_0.r_field_3), (rn_e_1 = INT64_C(256)), rn_e_0 != rn_e_1))) {
rn_fn_2(INT64_C(2));
return INT64_C(0);
}
int64_t rn_v_86 = ((rn_e_2 = rn_v_85), (rn_e_3 = rn_v_0.r_field_2), (rn_e_4 = rn_v_0.r_field_1), rn_fn_33(rn_e_2, rn_e_3, rn_e_4));
rn_fn_24(rn_v_86);
return rn_v_86;
rn_missing_return("bootstrap function");
return 0;
}
static int64_t rn_fn_36(void) {
int64_t rn_v_85 = rn_fn_14("alloc_array");
int64_t rn_v_86 = rn_fn_14("free");
int64_t rn_v_87 = rn_fn_14("text_byte_len");
int64_t rn_v_88 = rn_fn_14("text_copy_bytes");
int64_t rn_v_89 = rn_fn_14("unicode_class");
int64_t rn_v_90 = rn_fn_14("read_bytes_into");
int64_t rn_v_91 = rn_fn_14("read_source_into");
int64_t rn_v_92 = rn_fn_14("read_project_into");
int64_t rn_v_93 = rn_fn_14("source_parent_length");
int64_t rn_v_94 = rn_fn_14("argument_into");
int64_t rn_v_95 = rn_fn_14("write_bytes");
int64_t rn_v_96 = rn_fn_14("array_len");
int64_t rn_v_97 = rn_fn_14("sin");
int64_t rn_v_98 = rn_fn_14("cos");
int64_t rn_v_99 = rn_fn_14("sqrt");
int64_t rn_v_100 = rn_fn_14("abs_f64");
int64_t rn_v_101 = rn_fn_14("atan2");
int64_t rn_v_102 = rn_fn_14("rand");
int64_t rn_v_103 = rn_fn_14("now_ms");
int64_t rn_v_104 = rn_fn_14("elapsed_ms");
int64_t rn_v_105 = rn_fn_14("delta_seconds");
if ((_Bool)(rn_v_85)) {
return rn_i64_neg(INT64_C(1));
}
if ((_Bool)(rn_v_86)) {
return rn_i64_neg(INT64_C(2));
}
if ((_Bool)(rn_v_87)) {
return rn_i64_neg(INT64_C(3));
}
if ((_Bool)(rn_v_88)) {
return rn_i64_neg(INT64_C(4));
}
if ((_Bool)(rn_v_90)) {
return rn_i64_neg(INT64_C(5));
}
if ((_Bool)(rn_v_95)) {
return rn_i64_neg(INT64_C(6));
}
if ((_Bool)(rn_v_96)) {
return rn_i64_neg(INT64_C(7));
}
if ((_Bool)(rn_v_97)) {
return rn_i64_neg(INT64_C(8));
}
if ((_Bool)(rn_v_98)) {
return rn_i64_neg(INT64_C(9));
}
if ((_Bool)(rn_v_99)) {
return rn_i64_neg(INT64_C(10));
}
if ((_Bool)(rn_v_100)) {
return rn_i64_neg(INT64_C(11));
}
if ((_Bool)(rn_v_101)) {
return rn_i64_neg(INT64_C(12));
}
if ((_Bool)(rn_v_102)) {
return rn_i64_neg(INT64_C(13));
}
if ((_Bool)(rn_v_91)) {
return rn_i64_neg(INT64_C(14));
}
if ((_Bool)(rn_v_89)) {
return rn_i64_neg(INT64_C(15));
}
if ((_Bool)(rn_v_92)) {
return rn_i64_neg(INT64_C(16));
}
if ((_Bool)(rn_v_94)) {
return rn_i64_neg(INT64_C(17));
}
if ((_Bool)(rn_v_93)) {
return rn_i64_neg(INT64_C(18));
}
if ((_Bool)(rn_v_103)) {
return rn_i64_neg(INT64_C(19));
}
if ((_Bool)(rn_v_104)) {
return rn_i64_neg(INT64_C(20));
}
if ((_Bool)(rn_v_105)) {
return rn_i64_neg(INT64_C(21));
}
return INT64_C(0);
rn_missing_return("bootstrap function");
return 0;
}
static int64_t rn_fn_37(int64_t rn_v_85) {
int64_t rn_e_0;
int64_t rn_e_1;
int64_t rn_e_2;
int64_t rn_e_3;
int64_t rn_e_4;
int64_t rn_e_5;
int64_t rn_e_6;
int64_t rn_e_7;
int64_t rn_e_8;
int64_t rn_e_9;
int64_t rn_e_10;
int64_t rn_e_11;
int64_t rn_e_12;
int64_t rn_e_13;
int64_t rn_e_14;
int64_t rn_e_15;
int64_t rn_e_16;
int64_t rn_e_17;
int64_t rn_e_18;
int64_t rn_e_19;
int64_t rn_e_20;
int64_t rn_e_21;
int64_t rn_e_22;
int64_t rn_e_23;
int64_t rn_e_24;
int64_t rn_e_25;
if ((_Bool)(((rn_e_0 = rn_v_85), (rn_e_1 = INT64_C(0)), rn_e_0 > rn_e_1))) {
return rn_array_get(rn_v_23, ((rn_e_4 = ((rn_e_2 = rn_v_85), (rn_e_3 = INT64_C(5)), rn_i64_mul(rn_e_2, rn_e_3))), (rn_e_5 = INT64_C(4)), rn_i64_add(rn_e_4, rn_e_5)));
}
if ((_Bool)((((rn_e_6 = rn_v_85), (rn_e_7 = rn_i64_neg(INT64_C(4))), rn_e_6 == rn_e_7) || ((rn_e_8 = rn_v_85), (rn_e_9 = rn_i64_neg(INT64_C(6))), rn_e_8 == rn_e_9)))) {
return INT64_C(3);
}
if ((_Bool)((((rn_e_10 = rn_v_85), (rn_e_11 = rn_i64_neg(INT64_C(5))), rn_e_10 == rn_e_11) || ((rn_e_12 = rn_v_85), (rn_e_13 = rn_i64_neg(INT64_C(12))), rn_e_12 == rn_e_13)))) {
return INT64_C(2);
}
if ((_Bool)((((rn_e_14 = rn_v_85), (rn_e_15 = rn_i64_neg(INT64_C(13))), rn_e_14 == rn_e_15) || ((rn_e_16 = rn_v_85), (rn_e_17 = rn_i64_neg(INT64_C(19))), rn_e_16 == rn_e_17)))) {
return INT64_C(0);
}
if ((_Bool)(((rn_e_18 = rn_v_85), (rn_e_19 = rn_i64_neg(INT64_C(14))), rn_e_18 == rn_e_19))) {
return INT64_C(4);
}
if ((_Bool)(((rn_e_20 = rn_v_85), (rn_e_21 = rn_i64_neg(INT64_C(16))), rn_e_20 == rn_e_21))) {
return INT64_C(6);
}
if ((_Bool)((((rn_e_22 = rn_v_85), (rn_e_23 = rn_i64_neg(INT64_C(17))), rn_e_22 == rn_e_23) || ((rn_e_24 = rn_v_85), (rn_e_25 = rn_i64_neg(INT64_C(18))), rn_e_24 == rn_e_25)))) {
return INT64_C(2);
}
return INT64_C(1);
rn_missing_return("bootstrap function");
return 0;
}
static int64_t rn_fn_38(int64_t rn_v_85, int64_t rn_v_86) {
int64_t rn_e_0;
int64_t rn_e_1;
int64_t rn_e_2;
int64_t rn_e_3;
int64_t rn_e_4;
int64_t rn_e_5;
int64_t rn_e_6;
int64_t rn_e_7;
int64_t rn_e_8;
int64_t rn_e_9;
int64_t rn_e_10;
int64_t rn_e_11;
int64_t rn_e_12;
int64_t rn_e_13;
int64_t rn_e_14;
int64_t rn_e_15;
int64_t rn_e_16;
int64_t rn_e_17;
int64_t rn_e_18;
int64_t rn_e_19;
int64_t rn_e_20;
int64_t rn_e_21;
int64_t rn_e_22;
int64_t rn_e_23;
int64_t rn_e_24;
int64_t rn_e_25;
int64_t rn_e_26;
int64_t rn_e_27;
int64_t rn_e_28;
int64_t rn_e_29;
int64_t rn_e_30;
int64_t rn_e_31;
int64_t rn_e_32;
int64_t rn_e_33;
int64_t rn_e_34;
int64_t rn_e_35;
int64_t rn_e_36;
int64_t rn_e_37;
int64_t rn_e_38;
int64_t rn_e_39;
int64_t rn_e_40;
int64_t rn_e_41;
int64_t rn_e_42;
int64_t rn_e_43;
int64_t rn_e_44;
int64_t rn_e_45;
int64_t rn_e_46;
int64_t rn_e_47;
int64_t rn_e_48;
int64_t rn_e_49;
int64_t rn_e_50;
int64_t rn_e_51;
int64_t rn_e_52;
int64_t rn_e_53;
if ((_Bool)(((rn_e_0 = rn_v_85), (rn_e_1 = INT64_C(0)), rn_e_0 > rn_e_1))) {
return rn_array_get(rn_v_24, ((rn_e_6 = rn_array_get(rn_v_23, ((rn_e_4 = ((rn_e_2 = rn_v_85), (rn_e_3 = INT64_C(5)), rn_i64_mul(rn_e_2, rn_e_3))), (rn_e_5 = INT64_C(3)), rn_i64_add(rn_e_4, rn_e_5)))), (rn_e_7 = rn_v_86), rn_i64_add(rn_e_6, rn_e_7)));
}
if ((_Bool)(((rn_e_8 = rn_v_85), (rn_e_9 = rn_i64_neg(INT64_C(14))), rn_e_8 == rn_e_9))) {
if ((_Bool)((((rn_e_10 = rn_v_86), (rn_e_11 = INT64_C(0)), rn_e_10 == rn_e_11) || ((rn_e_12 = rn_v_86), (rn_e_13 = INT64_C(2)), rn_e_12 == rn_e_13)))) {
return INT64_C(4);
}
return INT64_C(1);
}
if ((_Bool)(((rn_e_14 = rn_v_85), (rn_e_15 = rn_i64_neg(INT64_C(15))), rn_e_14 == rn_e_15))) {
return INT64_C(1);
}
if ((_Bool)(((rn_e_16 = rn_v_85), (rn_e_17 = rn_i64_neg(INT64_C(16))), rn_e_16 == rn_e_17))) {
if ((_Bool)(((((rn_e_18 = rn_v_86), (rn_e_19 = INT64_C(0)), rn_e_18 == rn_e_19) || ((rn_e_20 = rn_v_86), (rn_e_21 = INT64_C(2)), rn_e_20 == rn_e_21)) || ((rn_e_22 = rn_v_86), (rn_e_23 = INT64_C(4)), rn_e_22 == rn_e_23)))) {
return INT64_C(4);
}
return INT64_C(1);
}
if ((_Bool)(((rn_e_24 = rn_v_85), (rn_e_25 = rn_i64_neg(INT64_C(18))), rn_e_24 == rn_e_25))) {
if ((_Bool)(((rn_e_26 = rn_v_86), (rn_e_27 = INT64_C(0)), rn_e_26 == rn_e_27))) {
return INT64_C(4);
}
return INT64_C(1);
}
if ((_Bool)(((rn_e_28 = rn_v_85), (rn_e_29 = rn_i64_neg(INT64_C(17))), rn_e_28 == rn_e_29))) {
if ((_Bool)(((rn_e_30 = rn_v_86), (rn_e_31 = INT64_C(1)), rn_e_30 == rn_e_31))) {
return INT64_C(4);
}
return INT64_C(1);
}
if ((_Bool)(((rn_e_32 = rn_v_85), (rn_e_33 = rn_i64_neg(INT64_C(19))), rn_e_32 <= rn_e_33))) {
return INT64_C(1);
}
if ((_Bool)(((rn_e_34 = rn_v_85), (rn_e_35 = rn_i64_neg(INT64_C(8))), rn_e_34 <= rn_e_35))) {
return INT64_C(6);
}
if ((_Bool)(((rn_e_36 = rn_v_85), (rn_e_37 = rn_i64_neg(INT64_C(1))), rn_e_36 == rn_e_37))) {
return INT64_C(1);
}
if ((_Bool)((((rn_e_38 = rn_v_85), (rn_e_39 = rn_i64_neg(INT64_C(2))), rn_e_38 == rn_e_39) || ((rn_e_40 = rn_v_85), (rn_e_41 = rn_i64_neg(INT64_C(7))), rn_e_40 == rn_e_41)))) {
return INT64_C(4);
}
if ((_Bool)(((rn_e_42 = rn_v_85), (rn_e_43 = rn_i64_neg(INT64_C(3))), rn_e_42 == rn_e_43))) {
return INT64_C(3);
}
if ((_Bool)(((rn_e_44 = rn_v_85), (rn_e_45 = rn_i64_neg(INT64_C(4))), rn_e_44 == rn_e_45))) {
if ((_Bool)(((rn_e_46 = rn_v_86), (rn_e_47 = INT64_C(0)), rn_e_46 == rn_e_47))) {
return INT64_C(4);
}
if ((_Bool)(((rn_e_48 = rn_v_86), (rn_e_49 = INT64_C(1)), rn_e_48 == rn_e_49))) {
return INT64_C(1);
}
return INT64_C(3);
}
if ((_Bool)(((rn_e_50 = rn_v_86), (rn_e_51 = INT64_C(0)), rn_e_50 == rn_e_51))) {
return INT64_C(3);
}
if ((_Bool)(((rn_e_52 = rn_v_86), (rn_e_53 = INT64_C(1)), rn_e_52 == rn_e_53))) {
return INT64_C(4);
}
return INT64_C(1);
rn_missing_return("bootstrap function");
return 0;
}
static int64_t rn_fn_39(int64_t rn_v_85) {
int64_t rn_e_0;
int64_t rn_e_1;
int64_t rn_e_2;
int64_t rn_e_3;
int64_t rn_e_4;
int64_t rn_e_5;
int64_t rn_match_0;
if ((_Bool)(((rn_e_0 = rn_v_85), (rn_e_1 = INT64_C(0)), rn_e_0 > rn_e_1))) {
return rn_array_get(rn_v_23, ((rn_e_4 = ((rn_e_2 = rn_v_85), (rn_e_3 = INT64_C(5)), rn_i64_mul(rn_e_2, rn_e_3))), (rn_e_5 = INT64_C(2)), rn_i64_add(rn_e_4, rn_e_5)));
}
{
rn_match_0 = rn_v_85;
if (rn_match_0 == -INT64_C(1)) {
return INT64_C(5);
}
else if (rn_match_0 == -INT64_C(2)) {
return INT64_C(0);
}
else if (rn_match_0 == -INT64_C(6)) {
return INT64_C(2);
}
else if (rn_match_0 == -INT64_C(8) || rn_match_0 == -INT64_C(9) || rn_match_0 == -INT64_C(10) || rn_match_0 == -INT64_C(11) || rn_match_0 == -INT64_C(12) || rn_match_0 == -INT64_C(13) || rn_match_0 == -INT64_C(21)) {
return INT64_C(6);
}
else if (1) {
return INT64_C(1);
}
}
rn_missing_return("bootstrap function");
return 0;
}
static void rn_fn_40(int64_t rn_v_85, int64_t rn_v_86, int64_t rn_v_87) {
int64_t rn_e_0;
int64_t rn_e_1;
int64_t rn_e_2;
int64_t rn_e_3;
if ((_Bool)(((rn_e_0 = rn_v_85), (rn_e_1 = rn_v_86), rn_e_0 != rn_e_1))) {
((rn_e_2 = INT64_C(7)), (rn_e_3 = rn_v_87), rn_fn_1(rn_e_2, rn_e_3));
}
}
static int64_t rn_fn_41(int64_t rn_v_85) {
int64_t rn_e_0;
int64_t rn_e_1;
int64_t rn_e_2;
int64_t rn_e_3;
int64_t rn_e_4;
int64_t rn_e_5;
int64_t rn_e_6;
int64_t rn_e_7;
int64_t rn_e_8;
int64_t rn_e_9;
int64_t rn_e_10;
int64_t rn_e_11;
return (((((rn_e_0 = rn_v_85), (rn_e_1 = rn_i64_neg(INT64_C(3))), rn_e_0 == rn_e_1) || ((rn_e_2 = rn_v_85), (rn_e_3 = rn_i64_neg(INT64_C(15))), rn_e_2 == rn_e_3)) || ((((rn_e_4 = rn_v_85), (rn_e_5 = rn_i64_neg(INT64_C(12))), rn_e_4 >= rn_e_5) && ((rn_e_6 = rn_v_85), (rn_e_7 = rn_i64_neg(INT64_C(8))), rn_e_6 <= rn_e_7)))) || ((((rn_e_8 = rn_v_85), (rn_e_9 = rn_i64_neg(INT64_C(21))), rn_e_8 >= rn_e_9) && ((rn_e_10 = rn_v_85), (rn_e_11 = rn_i64_neg(INT64_C(19))), rn_e_10 <= rn_e_11))));
rn_missing_return("bootstrap function");
return 0;
}
static void rn_fn_42(int64_t rn_v_85) {
rn_fn_17("rn_e_");
rn_fn_29(rn_v_85);
}
static int64_t rn_fn_43(int64_t rn_v_85, int64_t rn_v_86) {
int64_t rn_e_0;
int64_t rn_e_1;
int64_t rn_e_2;
int64_t rn_e_3;
int64_t rn_e_4;
int64_t rn_e_5;
int64_t rn_e_6;
int64_t rn_e_7;
int64_t rn_v_87 = rn_v_73;
if ((_Bool)(((rn_e_0 = rn_v_85), (rn_e_1 = ((rn_e_2 = INT64_C(8192)), (rn_e_3 = rn_v_87), rn_i64_sub(rn_e_2, rn_e_3))), rn_e_0 > rn_e_1))) {
((rn_e_4 = INT64_C(3)), (rn_e_5 = rn_v_86), rn_fn_1(rn_e_4, rn_e_5));
return INT64_C(0);
}
rn_v_73 = ((rn_e_6 = rn_v_87), (rn_e_7 = rn_v_85), rn_i64_add(rn_e_6, rn_e_7));
return rn_v_87;
rn_missing_return("bootstrap function");
return 0;
}
static void rn_fn_44(int64_t rn_v_85, int64_t rn_v_86) {
int64_t rn_e_0;
int64_t rn_e_1;
int64_t rn_e_2;
int64_t rn_e_3;
int64_t rn_e_4;
int64_t rn_e_5;
int64_t rn_e_6;
int64_t rn_e_7;
int64_t rn_e_8;
int64_t rn_e_9;
int64_t rn_e_10;
int64_t rn_e_11;
int64_t rn_e_12;
int64_t rn_e_13;
if ((_Bool)((((rn_e_0 = rn_v_17), (rn_e_1 = INT64_C(0)), rn_e_0 != rn_e_1) || ((rn_e_2 = rn_v_73), (rn_e_3 = rn_v_86), rn_e_2 == rn_e_3)))) {
return;
}
int64_t rn_v_87 = rn_v_16;
int64_t rn_v_88 = rn_v_86;
while ((_Bool)((((rn_e_4 = rn_v_88), (rn_e_5 = rn_v_73), rn_e_4 < rn_e_5) && ((rn_e_6 = rn_v_17), (rn_e_7 = INT64_C(0)), rn_e_6 == rn_e_7)))) {
((rn_e_8 = rn_v_16), (rn_e_9 = rn_array_get(rn_v_74, rn_v_88)), rn_fn_74(rn_e_8, rn_e_9));
rn_fn_42(rn_v_88);
rn_fn_17(";\n");
rn_v_88 = ((rn_e_10 = rn_v_88), (rn_e_11 = INT64_C(1)), rn_i64_add(rn_e_10, rn_e_11));
}
((rn_e_12 = rn_v_85), (rn_e_13 = rn_v_87), rn_fn_88(rn_e_12, rn_e_13));
}
static int64_t rn_fn_45(int64_t rn_v_85, int64_t rn_v_86, int64_t rn_v_87, int64_t rn_v_88) {
int64_t rn_e_0;
int64_t rn_e_1;
int64_t rn_e_2;
int64_t rn_e_3;
int64_t rn_e_4;
int64_t rn_e_5;
int64_t rn_e_6;
int64_t rn_e_7;
int64_t rn_e_8;
int64_t rn_e_9;
int64_t rn_e_10;
int64_t rn_e_11;
int64_t rn_e_12;
int64_t rn_e_13;
int64_t rn_e_14;
int64_t rn_e_15;
int64_t rn_e_16;
int64_t rn_e_17;
int64_t rn_e_18;
int64_t rn_e_19;
int64_t rn_e_20;
int64_t rn_e_21;
int64_t rn_e_22;
int64_t rn_e_23;
int64_t rn_e_24;
int64_t rn_e_25;
int64_t rn_e_26;
int64_t rn_e_27;
int64_t rn_e_28;
int64_t rn_e_29;
int64_t rn_e_30;
int64_t rn_e_31;
int64_t rn_e_32;
int64_t rn_e_33;
int64_t rn_e_34;
int64_t rn_e_35;
int64_t rn_e_36;
int64_t rn_e_37;
int64_t rn_e_38;
int64_t rn_e_39;
int64_t rn_e_40;
int64_t rn_e_41;
int64_t rn_e_42;
int64_t rn_e_43;
int64_t rn_e_44;
int64_t rn_e_45;
int64_t rn_e_46;
int64_t rn_e_47;
int64_t rn_e_48;
int64_t rn_e_49;
int64_t rn_e_50;
int64_t rn_e_51;
int64_t rn_e_52;
int64_t rn_e_53;
int64_t rn_e_54;
int64_t rn_e_55;
int64_t rn_e_56;
int64_t rn_e_57;
int64_t rn_e_58;
int64_t rn_e_59;
int64_t rn_e_60;
int64_t rn_e_61;
int64_t rn_e_62;
int64_t rn_e_63;
int64_t rn_e_64;
int64_t rn_e_65;
int64_t rn_e_66;
int64_t rn_e_67;
int64_t rn_e_68;
int64_t rn_e_69;
int64_t rn_e_70;
int64_t rn_e_71;
int64_t rn_e_72;
int64_t rn_e_73;
int64_t rn_e_74;
int64_t rn_e_75;
int64_t rn_e_76;
int64_t rn_e_77;
int64_t rn_e_78;
int64_t rn_e_79;
int64_t rn_e_80;
int64_t rn_e_81;
int64_t rn_e_82;
int64_t rn_e_83;
int64_t rn_e_84;
int64_t rn_e_85;
int64_t rn_e_86;
int64_t rn_e_87;
int64_t rn_e_88;
int64_t rn_e_89;
int64_t rn_e_90;
int64_t rn_e_91;
int64_t rn_e_92;
int64_t rn_e_93;
int64_t rn_e_94;
int64_t rn_e_95;
int64_t rn_e_96;
int64_t rn_e_97;
int64_t rn_e_98;
int64_t rn_e_99;
int64_t rn_e_100;
int64_t rn_e_101;
int64_t rn_e_102;
int64_t rn_e_103;
int64_t rn_e_104;
int64_t rn_e_105;
int64_t rn_e_106;
int64_t rn_e_107;
int64_t rn_e_108;
int64_t rn_e_109;
int64_t rn_e_110;
int64_t rn_e_111;
int64_t rn_e_112;
int64_t rn_e_113;
int64_t rn_e_114;
int64_t rn_e_115;
int64_t rn_e_116;
int64_t rn_e_117;
int64_t rn_e_118;
int64_t rn_e_119;
int64_t rn_e_120;
int64_t rn_e_121;
int64_t rn_e_122;
int64_t rn_e_123;
int64_t rn_e_124;
int64_t rn_e_125;
int64_t rn_e_126;
int64_t rn_e_127;
int64_t rn_e_128;
int64_t rn_e_129;
const char *rn_e_130;
int64_t rn_e_131;
int64_t rn_e_132;
int64_t rn_e_133;
int64_t rn_e_134;
int64_t rn_e_135;
int64_t rn_e_136;
int64_t rn_e_137;
int64_t rn_e_138;
int64_t rn_e_139;
int64_t rn_e_140;
if ((_Bool)(((rn_e_0 = rn_v_85), (rn_e_1 = INT64_C(0)), rn_e_0 == rn_e_1))) {
((rn_e_2 = INT64_C(6)), (rn_e_3 = rn_v_87), rn_fn_1(rn_e_2, rn_e_3));
return INT64_C(0);
}
if ((_Bool)(((rn_e_4 = rn_v_34), (rn_e_5 = INT64_C(0)), rn_e_4 != rn_e_5))) {
if ((_Bool)(((rn_e_6 = rn_v_35), (rn_e_7 = INT64_C(0)), rn_e_6 != rn_e_7))) {
((rn_e_8 = INT64_C(15)), (rn_e_9 = rn_v_87), rn_fn_1(rn_e_8, rn_e_9));
return INT64_C(0);
}
if ((_Bool)((((rn_e_10 = rn_v_85), (rn_e_11 = rn_i64_neg(INT64_C(7))), rn_e_10 != rn_e_11) && ((((rn_e_12 = rn_v_85), (rn_e_13 = INT64_C(0)), rn_e_12 <= rn_e_13) || ((rn_e_14 = rn_v_85), (rn_e_15 = rn_v_34), rn_e_14 >= rn_e_15)))))) {
((rn_e_16 = INT64_C(15)), (rn_e_17 = rn_v_87), rn_fn_1(rn_e_16, rn_e_17));
return INT64_C(0);
}
if ((_Bool)((((rn_e_18 = rn_v_85), (rn_e_19 = INT64_C(0)), rn_e_18 > rn_e_19) && ((rn_e_20 = rn_array_get(rn_v_29, rn_v_85)), (rn_e_21 = INT64_C(0)), rn_e_20 == rn_e_21)))) {
((rn_e_22 = INT64_C(15)), (rn_e_23 = rn_v_87), rn_fn_1(rn_e_22, rn_e_23));
return INT64_C(0);
}
}
else if ((_Bool)((((rn_e_24 = rn_v_85), (rn_e_25 = INT64_C(0)), rn_e_24 > rn_e_25) && ((rn_e_26 = rn_array_get(rn_v_29, rn_v_85)), (rn_e_27 = INT64_C(0)), rn_e_26 != rn_e_27)))) {
((rn_e_28 = INT64_C(15)), (rn_e_29 = rn_v_87), rn_fn_1(rn_e_28, rn_e_29));
return INT64_C(0);
}
if ((_Bool)(rn_v_39)) {
int64_t rn_v_89 = rn_fn_41(rn_v_85);
if ((_Bool)((!rn_v_89))) {
((rn_e_30 = INT64_C(14)), (rn_e_31 = rn_v_87), rn_fn_1(rn_e_30, rn_e_31));
return INT64_C(0);
}
}
if ((_Bool)(((rn_e_32 = rn_v_85), (rn_e_33 = rn_v_19), rn_e_32 == rn_e_33))) {
((rn_e_34 = INT64_C(9)), (rn_e_35 = rn_v_87), rn_fn_1(rn_e_34, rn_e_35));
return INT64_C(0);
}
if ((_Bool)(((rn_e_36 = rn_v_85), (rn_e_37 = INT64_C(0)), rn_e_36 > rn_e_37))) {
if ((_Bool)((!rn_v_38))) {
((rn_e_38 = INT64_C(9)), (rn_e_39 = rn_v_87), rn_fn_1(rn_e_38, rn_e_39));
return INT64_C(0);
}
if ((_Bool)(((rn_e_40 = rn_array_get(rn_v_27, rn_v_85)), (rn_e_41 = INT64_C(0)), rn_e_40 != rn_e_41))) {
if ((_Bool)(((rn_e_42 = rn_v_36), (rn_e_43 = INT64_C(0)), rn_e_42 == rn_e_43))) {
((rn_e_44 = INT64_C(13)), (rn_e_45 = rn_v_87), rn_fn_1(rn_e_44, rn_e_45));
return INT64_C(0);
}
rn_v_37 = ((rn_e_46 = rn_v_37), (rn_e_47 = INT64_C(1)), rn_i64_add(rn_e_46, rn_e_47));
}
}
if ((_Bool)((((rn_e_48 = rn_v_85), (rn_e_49 = rn_i64_neg(INT64_C(2))), rn_e_48 == rn_e_49) && ((rn_e_50 = rn_v_0.r_field_3), (rn_e_51 = INT64_C(41)), rn_e_50 != rn_e_51)))) {
int64_t rn_v_89 = ((rn_e_52 = rn_v_0.r_field_2), (rn_e_53 = rn_v_0.r_field_1), rn_fn_27(rn_e_52, rn_e_53));
if ((_Bool)((((rn_e_54 = rn_v_0.r_field_3), (rn_e_55 = INT64_C(256)), rn_e_54 != rn_e_55) || ((rn_e_56 = rn_v_89), (rn_e_57 = INT64_C(0)), rn_e_56 < rn_e_57)))) {
rn_fn_2(INT64_C(8));
return INT64_C(0);
}
if ((_Bool)((((rn_e_62 = rn_array_get(rn_v_22, ((rn_e_60 = ((rn_e_58 = rn_v_89), (rn_e_59 = INT64_C(5)), rn_i64_mul(rn_e_58, rn_e_59))), (rn_e_61 = INT64_C(4)), rn_i64_add(rn_e_60, rn_e_61)))), (rn_e_63 = INT64_C(0)), rn_e_62 == rn_e_63) || ((((rn_e_64 = rn_v_89), (rn_e_65 = rn_v_21), rn_e_64 < rn_e_65) && (!rn_v_20)))))) {
rn_fn_2(INT64_C(8));
return INT64_C(0);
}
}
if ((_Bool)((((((((((((rn_e_66 = rn_v_85), (rn_e_67 = rn_i64_neg(INT64_C(3))), rn_e_66 == rn_e_67) || ((rn_e_68 = rn_v_85), (rn_e_69 = rn_i64_neg(INT64_C(4))), rn_e_68 == rn_e_69)) || ((rn_e_70 = rn_v_85), (rn_e_71 = rn_i64_neg(INT64_C(15))), rn_e_70 == rn_e_71))) && (!rn_v_48))) || (((((((((rn_e_72 = rn_v_85), (rn_e_73 = rn_i64_neg(INT64_C(5))), rn_e_72 == rn_e_73) || ((rn_e_74 = rn_v_85), (rn_e_75 = rn_i64_neg(INT64_C(6))), rn_e_74 == rn_e_75)) || ((rn_e_76 = rn_v_85), (rn_e_77 = rn_i64_neg(INT64_C(14))), rn_e_76 == rn_e_77)) || ((rn_e_78 = rn_v_85), (rn_e_79 = rn_i64_neg(INT64_C(16))), rn_e_78 == rn_e_79)) || ((rn_e_80 = rn_v_85), (rn_e_81 = rn_i64_neg(INT64_C(18))), rn_e_80 == rn_e_81))) && (!rn_v_49)))) || (((((rn_e_82 = rn_v_85), (rn_e_83 = rn_i64_neg(INT64_C(8))), rn_e_82 <= rn_e_83) && ((rn_e_84 = rn_v_85), (rn_e_85 = rn_i64_neg(INT64_C(13))), rn_e_84 >= rn_e_85)) && (!rn_v_50)))) || ((((rn_e_86 = rn_v_85), (rn_e_87 = rn_i64_neg(INT64_C(17))), rn_e_86 == rn_e_87) && (!rn_v_52)))) || ((((rn_e_88 = rn_v_85), (rn_e_89 = rn_i64_neg(INT64_C(19))), rn_e_88 <= rn_e_89) && (!rn_v_51)))))) {
((rn_e_90 = INT64_C(10)), (rn_e_91 = rn_v_87), rn_fn_1(rn_e_90, rn_e_91));
return INT64_C(0);
}
int64_t rn_v_89 = rn_fn_37(rn_v_85);
int64_t rn_v_90 = ((rn_e_92 = rn_v_89), (rn_e_93 = INT64_C(1)), rn_e_92 > rn_e_93);
int64_t rn_v_91 = rn_v_16;
int64_t rn_v_92 = INT64_C(0);
if ((_Bool)(rn_v_90)) {
rn_v_92 = ((rn_e_94 = rn_v_89), (rn_e_95 = rn_v_87), rn_fn_43(rn_e_94, rn_e_95));
}
else {
rn_fn_17("(");
}
int64_t rn_v_93 = INT64_C(0);
if ((_Bool)(((rn_e_96 = rn_v_0.r_field_3), (rn_e_97 = INT64_C(41)), rn_e_96 != rn_e_97))) {
while ((_Bool)(((rn_e_98 = rn_v_17), (rn_e_99 = INT64_C(0)), rn_e_98 == rn_e_99))) {
if ((_Bool)(((rn_e_100 = rn_v_93), (rn_e_101 = rn_v_89), rn_e_100 >= rn_e_101))) {
((rn_e_102 = INT64_C(9)), (rn_e_103 = rn_v_0.r_field_2), rn_fn_1(rn_e_102, rn_e_103));
break;
}
int64_t rn_v_94 = ((rn_e_104 = rn_v_85), (rn_e_105 = rn_v_93), rn_fn_38(rn_e_104, rn_e_105));
int64_t rn_v_95 = rn_v_0.r_field_2;
if ((_Bool)(rn_v_90)) {
rn_array_set(rn_v_74, ((rn_e_106 = rn_v_92), (rn_e_107 = rn_v_93), rn_i64_add(rn_e_106, rn_e_107)), rn_v_94);
rn_fn_17("(");
rn_fn_42(((rn_e_108 = rn_v_92), (rn_e_109 = rn_v_93), rn_i64_add(rn_e_108, rn_e_109)));
rn_fn_17(" = ");
}
int64_t rn_v_96 = ((rn_e_110 = INT64_C(1)), (rn_e_111 = rn_v_86), rn_fn_94(rn_e_110, rn_e_111));
if ((_Bool)((((rn_e_112 = rn_v_85), (rn_e_113 = rn_i64_neg(INT64_C(7))), rn_e_112 != rn_e_113) || ((rn_e_114 = rn_v_96), (rn_e_115 = INT64_C(7)), rn_e_114 != rn_e_115)))) {
((rn_e_116 = rn_v_94), (rn_e_117 = rn_v_96), (rn_e_118 = rn_v_95), rn_fn_40(rn_e_116, rn_e_117, rn_e_118));
}
if ((_Bool)(rn_v_90)) {
rn_fn_17("), ");
}
rn_v_93 = ((rn_e_119 = rn_v_93), (rn_e_120 = INT64_C(1)), rn_i64_add(rn_e_119, rn_e_120));
int64_t rn_v_97 = rn_fn_15(INT64_C(44));
if ((_Bool)((!rn_v_97))) {
break;
}
if ((_Bool)((!rn_v_90))) {
rn_fn_17(", ");
}
}
}
if ((_Bool)(((rn_e_121 = rn_v_89), (rn_e_122 = rn_v_93), rn_e_121 != rn_e_122))) {
((rn_e_123 = INT64_C(9)), (rn_e_124 = rn_v_0.r_field_2), rn_fn_1(rn_e_123, rn_e_124));
}
rn_fn_16(INT64_C(41));
if ((_Bool)((rn_v_90 && ((rn_e_125 = rn_v_17), (rn_e_126 = INT64_C(0)), rn_e_125 == rn_e_126)))) {
((rn_e_127 = rn_v_88), (rn_e_128 = rn_v_91), rn_fn_88(rn_e_127, rn_e_128));
((rn_e_129 = rn_v_88), (rn_e_130 = "("), rn_fn_21(rn_e_129, rn_e_130));
rn_fn_17("(");
rn_v_93 = INT64_C(0);
while ((_Bool)((((rn_e_131 = rn_v_93), (rn_e_132 = rn_v_89), rn_e_131 < rn_e_132) && ((rn_e_133 = rn_v_17), (rn_e_134 = INT64_C(0)), rn_e_133 == rn_e_134)))) {
if ((_Bool)(((rn_e_135 = rn_v_93), (rn_e_136 = INT64_C(0)), rn_e_135 != rn_e_136))) {
rn_fn_17(", ");
}
rn_fn_42(((rn_e_137 = rn_v_92), (rn_e_138 = rn_v_93), rn_i64_add(rn_e_137, rn_e_138)));
rn_v_93 = ((rn_e_139 = rn_v_93), (rn_e_140 = INT64_C(1)), rn_i64_add(rn_e_139, rn_e_140));
}
rn_fn_17(")");
}
rn_fn_17(")");
return rn_fn_39(rn_v_85);
rn_missing_return("bootstrap function");
return 0;
}
static int64_t rn_fn_46(int64_t rn_v_85, int64_t rn_v_86) {
int64_t rn_e_0;
int64_t rn_e_1;
int64_t rn_e_2;
int64_t rn_e_3;
int64_t rn_e_4;
int64_t rn_e_5;
int64_t rn_e_6;
int64_t rn_e_7;
int64_t rn_e_8;
int64_t rn_e_9;
int64_t rn_e_10;
int64_t rn_e_11;
int64_t rn_e_12;
int64_t rn_e_13;
int64_t rn_v_87 = rn_v_57;
while ((_Bool)(((rn_e_0 = rn_v_87), (rn_e_1 = INT64_C(0)), rn_e_0 > rn_e_1))) {
int64_t rn_v_88 = ((rn_e_2 = rn_v_87), (rn_e_3 = INT64_C(6)), rn_i64_mul(rn_e_2, rn_e_3));
int64_t rn_v_89 = ((rn_e_4 = rn_v_85), (rn_e_5 = rn_v_86), (rn_e_6 = rn_array_get(rn_v_53, rn_v_88)), (rn_e_7 = rn_array_get(rn_v_53, ((rn_e_8 = rn_v_88), (rn_e_9 = INT64_C(1)), rn_i64_add(rn_e_8, rn_e_9)))), rn_fn_26(rn_e_4, rn_e_5, rn_e_6, rn_e_7));
if ((_Bool)(rn_v_89)) {
return ((rn_e_10 = rn_v_87), (rn_e_11 = INT64_C(16)), rn_i64_add(rn_e_10, rn_e_11));
}
rn_v_87 = ((rn_e_12 = rn_v_87), (rn_e_13 = INT64_C(1)), rn_i64_sub(rn_e_12, rn_e_13));
}
return INT64_C(0);
rn_missing_return("bootstrap function");
return 0;
}
static int64_t rn_fn_47(int64_t rn_v_85, int64_t rn_v_86, int64_t rn_v_87, int64_t rn_v_88) {
int64_t rn_e_0;
int64_t rn_e_1;
int64_t rn_e_2;
int64_t rn_e_3;
int64_t rn_e_4;
int64_t rn_e_5;
int64_t rn_e_6;
int64_t rn_e_7;
int64_t rn_e_8;
int64_t rn_e_9;
int64_t rn_e_10;
int64_t rn_e_11;
int64_t rn_e_12;
int64_t rn_e_13;
int64_t rn_v_89 = INT64_C(0);
while ((_Bool)(((rn_e_0 = rn_v_89), (rn_e_1 = rn_v_86), rn_e_0 < rn_e_1))) {
int64_t rn_v_90 = ((rn_e_4 = (((rn_e_2 = rn_v_85), (rn_e_3 = rn_v_89), rn_i64_add(rn_e_2, rn_e_3)))), (rn_e_5 = INT64_C(3)), rn_i64_mul(rn_e_4, rn_e_5));
int64_t rn_v_91 = ((rn_e_6 = rn_v_87), (rn_e_7 = rn_v_88), (rn_e_8 = rn_array_get(rn_v_55, rn_v_90)), (rn_e_9 = rn_array_get(rn_v_55, ((rn_e_10 = rn_v_90), (rn_e_11 = INT64_C(1)), rn_i64_add(rn_e_10, rn_e_11)))), rn_fn_26(rn_e_6, rn_e_7, rn_e_8, rn_e_9));
if ((_Bool)(rn_v_91)) {
return rn_v_89;
}
rn_v_89 = ((rn_e_12 = rn_v_89), (rn_e_13 = INT64_C(1)), rn_i64_add(rn_e_12, rn_e_13));
}
return rn_i64_neg(INT64_C(1));
rn_missing_return("bootstrap function");
return 0;
}
static void rn_fn_48(int64_t rn_v_85) {
rn_fn_17("struct rn_t_");
rn_fn_29(rn_v_85);
}
static void rn_fn_49(int64_t rn_v_85, int64_t rn_v_86) {
int64_t rn_e_0;
int64_t rn_e_1;
int64_t rn_v_87 = rn_v_16;
rn_fn_48(rn_v_86);
rn_fn_17(" ");
((rn_e_0 = rn_v_85), (rn_e_1 = rn_v_87), rn_fn_88(rn_e_0, rn_e_1));
}
static int64_t rn_fn_50(int64_t rn_v_85) {
int64_t rn_e_0;
int64_t rn_e_1;
int64_t rn_e_2;
int64_t rn_e_3;
int64_t rn_e_4;
int64_t rn_e_5;
int64_t rn_e_6;
int64_t rn_e_7;
int64_t rn_e_8;
int64_t rn_e_9;
int64_t rn_e_10;
int64_t rn_e_11;
int64_t rn_e_12;
int64_t rn_e_13;
int64_t rn_e_14;
int64_t rn_e_15;
int64_t rn_e_16;
int64_t rn_e_17;
int64_t rn_e_18;
int64_t rn_e_19;
int64_t rn_e_20;
int64_t rn_e_21;
int64_t rn_e_22;
int64_t rn_e_23;
int64_t rn_e_24;
int64_t rn_e_25;
int64_t rn_e_26;
int64_t rn_e_27;
int64_t rn_e_28;
int64_t rn_e_29;
int64_t rn_e_30;
int64_t rn_e_31;
int64_t rn_v_86 = INT64_C(0);
rn_v_86 = rn_v_85;
while ((_Bool)((((rn_e_0 = rn_v_17), (rn_e_1 = INT64_C(0)), rn_e_0 == rn_e_1) && ((rn_e_2 = rn_v_0.r_field_3), (rn_e_3 = INT64_C(46)), rn_e_2 == rn_e_3)))) {
rn_fn_12();
if ((_Bool)(((rn_e_4 = rn_v_0.r_field_3), (rn_e_5 = INT64_C(256)), rn_e_4 != rn_e_5))) {
rn_fn_2(INT64_C(2));
break;
}
if ((_Bool)((((rn_e_6 = rn_v_86), (rn_e_7 = INT64_C(16)), rn_e_6 <= rn_e_7) || ((rn_e_8 = rn_v_86), (rn_e_9 = INT64_C(1024)), rn_e_8 >= rn_e_9)))) {
rn_fn_2(INT64_C(7));
break;
}
int64_t rn_v_87 = ((rn_e_12 = (((rn_e_10 = rn_v_86), (rn_e_11 = INT64_C(16)), rn_i64_sub(rn_e_10, rn_e_11)))), (rn_e_13 = INT64_C(6)), rn_i64_mul(rn_e_12, rn_e_13));
int64_t rn_v_88 = rn_array_get(rn_v_53, ((rn_e_14 = rn_v_87), (rn_e_15 = INT64_C(2)), rn_i64_add(rn_e_14, rn_e_15)));
int64_t rn_v_89 = rn_array_get(rn_v_53, ((rn_e_16 = rn_v_87), (rn_e_17 = INT64_C(3)), rn_i64_add(rn_e_16, rn_e_17)));
int64_t rn_v_90 = ((rn_e_18 = rn_v_88), (rn_e_19 = rn_v_89), (rn_e_20 = rn_v_0.r_field_2), (rn_e_21 = rn_v_0.r_field_1), rn_fn_47(rn_e_18, rn_e_19, rn_e_20, rn_e_21));
if ((_Bool)(((rn_e_22 = rn_v_90), (rn_e_23 = INT64_C(0)), rn_e_22 < rn_e_23))) {
rn_fn_2(INT64_C(6));
break;
}
rn_v_86 = rn_array_get(rn_v_55, ((rn_e_28 = ((rn_e_26 = (((rn_e_24 = rn_v_88), (rn_e_25 = rn_v_90), rn_i64_add(rn_e_24, rn_e_25)))), (rn_e_27 = INT64_C(3)), rn_i64_mul(rn_e_26, rn_e_27))), (rn_e_29 = INT64_C(2)), rn_i64_add(rn_e_28, rn_e_29)));
rn_fn_17(".");
rn_fn_25(((rn_e_30 = rn_v_88), (rn_e_31 = rn_v_90), rn_i64_add(rn_e_30, rn_e_31)));
rn_fn_12();
}
return rn_v_86;
rn_missing_return("bootstrap function");
return 0;
}
static void rn_fn_51(int64_t rn_v_85, int64_t rn_v_86) {
int64_t rn_e_0;
int64_t rn_e_1;
int64_t rn_e_2;
int64_t rn_e_3;
int64_t rn_e_4;
int64_t rn_e_5;
int64_t rn_e_6;
int64_t rn_e_7;
int64_t rn_e_8;
int64_t rn_e_9;
int64_t rn_e_10;
int64_t rn_e_11;
int64_t rn_e_12;
int64_t rn_e_13;
int64_t rn_e_14;
int64_t rn_e_15;
int64_t rn_e_16;
int64_t rn_e_17;
int64_t rn_e_18;
int64_t rn_e_19;
int64_t rn_e_20;
int64_t rn_e_21;
int64_t rn_e_22;
int64_t rn_e_23;
int64_t rn_e_24;
int64_t rn_e_25;
int64_t rn_e_26;
int64_t rn_e_27;
int64_t rn_e_28;
int64_t rn_e_29;
int64_t rn_e_30;
int64_t rn_e_31;
int64_t rn_e_32;
int64_t rn_e_33;
int64_t rn_e_34;
int64_t rn_e_35;
int64_t rn_e_36;
int64_t rn_e_37;
int64_t rn_e_38;
int64_t rn_e_39;
int64_t rn_e_40;
int64_t rn_e_41;
int64_t rn_e_42;
int64_t rn_e_43;
int64_t rn_e_44;
int64_t rn_e_45;
int64_t rn_e_46;
int64_t rn_e_47;
int64_t rn_e_48;
int64_t rn_e_49;
int64_t rn_e_50;
int64_t rn_e_51;
int64_t rn_e_52;
int64_t rn_e_53;
int64_t rn_e_54;
int64_t rn_e_55;
int64_t rn_e_56;
int64_t rn_v_87 = ((rn_e_2 = (((rn_e_0 = rn_v_85), (rn_e_1 = INT64_C(16)), rn_i64_sub(rn_e_0, rn_e_1)))), (rn_e_3 = INT64_C(6)), rn_i64_mul(rn_e_2, rn_e_3));
int64_t rn_v_88 = rn_array_get(rn_v_53, ((rn_e_4 = rn_v_87), (rn_e_5 = INT64_C(2)), rn_i64_add(rn_e_4, rn_e_5)));
int64_t rn_v_89 = rn_array_get(rn_v_53, ((rn_e_6 = rn_v_87), (rn_e_7 = INT64_C(3)), rn_i64_add(rn_e_6, rn_e_7)));
int64_t rn_v_90 = rn_v_59;
if ((_Bool)(((rn_e_10 = ((rn_e_8 = rn_v_90), (rn_e_9 = rn_v_89), rn_i64_add(rn_e_8, rn_e_9))), (rn_e_11 = INT64_C(4096)), rn_e_10 > rn_e_11))) {
rn_fn_2(INT64_C(3));
return;
}
rn_v_59 = ((rn_e_12 = rn_v_90), (rn_e_13 = rn_v_89), rn_i64_add(rn_e_12, rn_e_13));
int64_t rn_v_91 = INT64_C(0);
int64_t rn_v_92 = INT64_C(0);
while ((_Bool)(((rn_e_14 = rn_v_92), (rn_e_15 = rn_v_89), rn_e_14 < rn_e_15))) {
rn_array_set(rn_v_56, ((rn_e_16 = rn_v_90), (rn_e_17 = rn_v_92), rn_i64_add(rn_e_16, rn_e_17)), INT64_C(0));
rn_v_92 = ((rn_e_18 = rn_v_92), (rn_e_19 = INT64_C(1)), rn_i64_add(rn_e_18, rn_e_19));
}
rn_fn_17("(");
((rn_e_20 = rn_v_16), (rn_e_21 = rn_v_85), rn_fn_49(rn_e_20, rn_e_21));
rn_fn_17("){");
while ((_Bool)((((rn_e_22 = rn_v_17), (rn_e_23 = INT64_C(0)), rn_e_22 == rn_e_23) && ((rn_e_24 = rn_v_0.r_field_3), (rn_e_25 = INT64_C(125)), rn_e_24 != rn_e_25)))) {
int64_t rn_v_93 = rn_v_0.r_field_2;
if ((_Bool)(((rn_e_26 = rn_v_0.r_field_3), (rn_e_27 = INT64_C(256)), rn_e_26 != rn_e_27))) {
rn_fn_2(INT64_C(2));
break;
}
int64_t rn_v_94 = ((rn_e_28 = rn_v_88), (rn_e_29 = rn_v_89), (rn_e_30 = rn_v_0.r_field_2), (rn_e_31 = rn_v_0.r_field_1), rn_fn_47(rn_e_28, rn_e_29, rn_e_30, rn_e_31));
if ((_Bool)(((rn_e_32 = rn_v_94), (rn_e_33 = INT64_C(0)), rn_e_32 < rn_e_33))) {
rn_fn_2(INT64_C(6));
break;
}
if ((_Bool)(((rn_e_36 = rn_array_get(rn_v_56, ((rn_e_34 = rn_v_90), (rn_e_35 = rn_v_94), rn_i64_add(rn_e_34, rn_e_35)))), (rn_e_37 = INT64_C(0)), rn_e_36 != rn_e_37))) {
rn_fn_2(INT64_C(6));
break;
}
rn_array_set(rn_v_56, ((rn_e_38 = rn_v_90), (rn_e_39 = rn_v_94), rn_i64_add(rn_e_38, rn_e_39)), INT64_C(1));
rn_v_91 = ((rn_e_40 = rn_v_91), (rn_e_41 = INT64_C(1)), rn_i64_add(rn_e_40, rn_e_41));
rn_fn_17(".");
rn_fn_25(((rn_e_42 = rn_v_88), (rn_e_43 = rn_v_94), rn_i64_add(rn_e_42, rn_e_43)));
rn_fn_12();
rn_fn_16(INT64_C(58));
rn_fn_17(" = ");
int64_t rn_v_95 = ((rn_e_44 = INT64_C(1)), (rn_e_45 = rn_v_86), rn_fn_94(rn_e_44, rn_e_45));
((rn_e_46 = rn_array_get(rn_v_55, ((rn_e_53 = ((rn_e_51 = (((rn_e_49 = rn_v_88), (rn_e_50 = rn_v_94), rn_i64_add(rn_e_49, rn_e_50)))), (rn_e_52 = INT64_C(3)), rn_i64_mul(rn_e_51, rn_e_52))), (rn_e_54 = INT64_C(2)), rn_i64_add(rn_e_53, rn_e_54)))), (rn_e_47 = rn_v_95), (rn_e_48 = rn_v_93), rn_fn_40(rn_e_46, rn_e_47, rn_e_48));
int64_t rn_v_96 = rn_fn_15(INT64_C(44));
if ((_Bool)((!rn_v_96))) {
break;
}
rn_fn_17(", ");
}
rn_v_59 = rn_v_90;
if ((_Bool)(((rn_e_55 = rn_v_91), (rn_e_56 = rn_v_89), rn_e_55 != rn_e_56))) {
rn_fn_2(INT64_C(9));
}
rn_fn_16(INT64_C(125));
rn_fn_17("}");
}
static int64_t rn_fn_52(int64_t rn_v_85, int64_t rn_v_86) {
int64_t rn_e_0;
int64_t rn_e_1;
int64_t rn_e_2;
int64_t rn_e_3;
int64_t rn_e_4;
int64_t rn_e_5;
int64_t rn_e_6;
int64_t rn_e_7;
int64_t rn_e_8;
int64_t rn_e_9;
int64_t rn_e_10;
int64_t rn_e_11;
int64_t rn_e_12;
int64_t rn_e_13;
int64_t rn_v_87 = rn_v_68;
while ((_Bool)(((rn_e_0 = rn_v_87), (rn_e_1 = INT64_C(0)), rn_e_0 > rn_e_1))) {
int64_t rn_v_88 = ((rn_e_2 = rn_v_87), (rn_e_3 = INT64_C(6)), rn_i64_mul(rn_e_2, rn_e_3));
int64_t rn_v_89 = ((rn_e_4 = rn_v_85), (rn_e_5 = rn_v_86), (rn_e_6 = rn_array_get(rn_v_60, rn_v_88)), (rn_e_7 = rn_array_get(rn_v_60, ((rn_e_8 = rn_v_88), (rn_e_9 = INT64_C(1)), rn_i64_add(rn_e_8, rn_e_9)))), rn_fn_26(rn_e_4, rn_e_5, rn_e_6, rn_e_7));
if ((_Bool)(rn_v_89)) {
return ((rn_e_10 = rn_v_87), (rn_e_11 = INT64_C(1024)), rn_i64_add(rn_e_10, rn_e_11));
}
rn_v_87 = ((rn_e_12 = rn_v_87), (rn_e_13 = INT64_C(1)), rn_i64_sub(rn_e_12, rn_e_13));
}
return INT64_C(0);
rn_missing_return("bootstrap function");
return 0;
}
static int64_t rn_fn_53(int64_t rn_v_85, int64_t rn_v_86, int64_t rn_v_87, int64_t rn_v_88) {
int64_t rn_e_0;
int64_t rn_e_1;
int64_t rn_e_2;
int64_t rn_e_3;
int64_t rn_e_4;
int64_t rn_e_5;
int64_t rn_e_6;
int64_t rn_e_7;
int64_t rn_e_8;
int64_t rn_e_9;
int64_t rn_e_10;
int64_t rn_e_11;
int64_t rn_e_12;
int64_t rn_e_13;
int64_t rn_v_89 = INT64_C(0);
while ((_Bool)(((rn_e_0 = rn_v_89), (rn_e_1 = rn_v_86), rn_e_0 < rn_e_1))) {
int64_t rn_v_90 = ((rn_e_4 = (((rn_e_2 = rn_v_85), (rn_e_3 = rn_v_89), rn_i64_add(rn_e_2, rn_e_3)))), (rn_e_5 = INT64_C(4)), rn_i64_mul(rn_e_4, rn_e_5));
int64_t rn_v_91 = ((rn_e_6 = rn_v_87), (rn_e_7 = rn_v_88), (rn_e_8 = rn_array_get(rn_v_61, rn_v_90)), (rn_e_9 = rn_array_get(rn_v_61, ((rn_e_10 = rn_v_90), (rn_e_11 = INT64_C(1)), rn_i64_add(rn_e_10, rn_e_11)))), rn_fn_26(rn_e_6, rn_e_7, rn_e_8, rn_e_9));
if ((_Bool)(rn_v_91)) {
return rn_v_89;
}
rn_v_89 = ((rn_e_12 = rn_v_89), (rn_e_13 = INT64_C(1)), rn_i64_add(rn_e_12, rn_e_13));
}
return rn_i64_neg(INT64_C(1));
rn_missing_return("bootstrap function");
return 0;
}
static int64_t rn_fn_54(int64_t rn_v_85) {
int64_t rn_e_0;
int64_t rn_e_1;
int64_t rn_e_2;
int64_t rn_e_3;
int64_t rn_e_4;
int64_t rn_e_5;
int64_t rn_e_6;
int64_t rn_e_7;
int64_t rn_e_8;
int64_t rn_e_9;
if ((_Bool)(((rn_e_0 = rn_v_85), (rn_e_1 = INT64_C(1024)), rn_e_0 <= rn_e_1))) {
return 0;
}
return ((rn_e_8 = rn_array_get(rn_v_60, ((rn_e_6 = ((rn_e_4 = (((rn_e_2 = rn_v_85), (rn_e_3 = INT64_C(1024)), rn_i64_sub(rn_e_2, rn_e_3)))), (rn_e_5 = INT64_C(6)), rn_i64_mul(rn_e_4, rn_e_5))), (rn_e_7 = INT64_C(4)), rn_i64_add(rn_e_6, rn_e_7)))), (rn_e_9 = INT64_C(0)), rn_e_8 != rn_e_9);
rn_missing_return("bootstrap function");
return 0;
}
static int64_t rn_fn_55(int64_t rn_v_85) {
int64_t rn_e_0;
int64_t rn_e_1;
int64_t rn_e_2;
int64_t rn_e_3;
int64_t rn_e_4;
int64_t rn_e_5;
int64_t rn_e_6;
int64_t rn_e_7;
int64_t rn_e_8;
int64_t rn_e_9;
int64_t rn_e_10;
int64_t rn_e_11;
int64_t rn_e_12;
int64_t rn_e_13;
int64_t rn_e_14;
int64_t rn_e_15;
if ((_Bool)(((rn_e_0 = rn_v_0.r_field_3), (rn_e_1 = INT64_C(256)), rn_e_0 != rn_e_1))) {
rn_fn_2(INT64_C(2));
return INT64_C(0);
}
int64_t rn_v_86 = ((rn_e_4 = (((rn_e_2 = rn_v_85), (rn_e_3 = INT64_C(1024)), rn_i64_sub(rn_e_2, rn_e_3)))), (rn_e_5 = INT64_C(6)), rn_i64_mul(rn_e_4, rn_e_5));
int64_t rn_v_87 = ((rn_e_6 = rn_array_get(rn_v_60, ((rn_e_10 = rn_v_86), (rn_e_11 = INT64_C(2)), rn_i64_add(rn_e_10, rn_e_11)))), (rn_e_7 = rn_array_get(rn_v_60, ((rn_e_12 = rn_v_86), (rn_e_13 = INT64_C(3)), rn_i64_add(rn_e_12, rn_e_13)))), (rn_e_8 = rn_v_0.r_field_2), (rn_e_9 = rn_v_0.r_field_1), rn_fn_53(rn_e_6, rn_e_7, rn_e_8, rn_e_9));
if ((_Bool)(((rn_e_14 = rn_v_87), (rn_e_15 = INT64_C(0)), rn_e_14 < rn_e_15))) {
rn_fn_2(INT64_C(6));
return INT64_C(0);
}
rn_fn_12();
return rn_v_87;
rn_missing_return("bootstrap function");
return 0;
}
static void rn_fn_56(int64_t rn_v_85) {
int64_t rn_e_0;
int64_t rn_e_1;
rn_fn_17("struct rn_enum_");
rn_fn_29(((rn_e_0 = rn_v_85), (rn_e_1 = INT64_C(1024)), rn_i64_sub(rn_e_0, rn_e_1)));
}
static void rn_fn_57(int64_t rn_v_85) {
rn_fn_17("((");
rn_fn_56(rn_v_85);
rn_fn_17("){0})");
}
static void rn_fn_58(int64_t rn_v_85) {
int64_t rn_e_0;
int64_t rn_e_1;
int64_t rn_e_2;
int64_t rn_e_3;
int64_t rn_e_4;
int64_t rn_e_5;
int64_t rn_e_6;
int64_t rn_e_7;
int64_t rn_e_8;
int64_t rn_e_9;
int64_t rn_e_10;
int64_t rn_e_11;
int64_t rn_e_12;
int64_t rn_e_13;
int64_t rn_e_14;
int64_t rn_e_15;
int64_t rn_e_16;
int64_t rn_e_17;
int64_t rn_e_18;
int64_t rn_e_19;
int64_t rn_e_20;
int64_t rn_e_21;
int64_t rn_e_22;
int64_t rn_e_23;
int64_t rn_e_24;
int64_t rn_e_25;
int64_t rn_e_26;
int64_t rn_e_27;
int64_t rn_e_28;
int64_t rn_e_29;
int64_t rn_e_30;
int64_t rn_e_31;
int64_t rn_e_32;
int64_t rn_e_33;
int64_t rn_v_86 = ((rn_e_2 = (((rn_e_0 = rn_v_85), (rn_e_1 = INT64_C(1024)), rn_i64_sub(rn_e_0, rn_e_1)))), (rn_e_3 = INT64_C(6)), rn_i64_mul(rn_e_2, rn_e_3));
int64_t rn_v_87 = rn_array_get(rn_v_60, ((rn_e_4 = rn_v_86), (rn_e_5 = INT64_C(2)), rn_i64_add(rn_e_4, rn_e_5)));
int64_t rn_v_88 = rn_array_get(rn_v_60, ((rn_e_6 = rn_v_86), (rn_e_7 = INT64_C(3)), rn_i64_add(rn_e_6, rn_e_7)));
rn_fn_56(rn_v_85);
rn_fn_17(" { int64_t tag; union {\n");
int64_t rn_v_89 = INT64_C(0);
while ((_Bool)((((rn_e_8 = rn_v_89), (rn_e_9 = rn_v_88), rn_e_8 < rn_e_9) && ((rn_e_10 = rn_v_17), (rn_e_11 = INT64_C(0)), rn_e_10 == rn_e_11)))) {
int64_t rn_v_90 = ((rn_e_14 = (((rn_e_12 = rn_v_87), (rn_e_13 = rn_v_89), rn_i64_add(rn_e_12, rn_e_13)))), (rn_e_15 = INT64_C(4)), rn_i64_mul(rn_e_14, rn_e_15));
int64_t rn_v_91 = rn_array_get(rn_v_61, ((rn_e_16 = rn_v_90), (rn_e_17 = INT64_C(3)), rn_i64_add(rn_e_16, rn_e_17)));
if ((_Bool)(((rn_e_18 = rn_v_91), (rn_e_19 = INT64_C(0)), rn_e_18 != rn_e_19))) {
rn_fn_17("struct { ");
int64_t rn_v_92 = INT64_C(0);
while ((_Bool)((((rn_e_20 = rn_v_92), (rn_e_21 = rn_v_91), rn_e_20 < rn_e_21) && ((rn_e_22 = rn_v_17), (rn_e_23 = INT64_C(0)), rn_e_22 == rn_e_23)))) {
((rn_e_24 = rn_v_16), (rn_e_25 = rn_array_get(rn_v_62, ((rn_e_28 = rn_array_get(rn_v_61, ((rn_e_26 = rn_v_90), (rn_e_27 = INT64_C(2)), rn_i64_add(rn_e_26, rn_e_27)))), (rn_e_29 = rn_v_92), rn_i64_add(rn_e_28, rn_e_29)))), rn_fn_74(rn_e_24, rn_e_25));
rn_fn_17("f");
rn_fn_29(rn_v_92);
rn_fn_17("; ");
rn_v_92 = ((rn_e_30 = rn_v_92), (rn_e_31 = INT64_C(1)), rn_i64_add(rn_e_30, rn_e_31));
}
rn_fn_17("} v");
rn_fn_29(rn_v_89);
rn_fn_17(";\n");
}
rn_v_89 = ((rn_e_32 = rn_v_89), (rn_e_33 = INT64_C(1)), rn_i64_add(rn_e_32, rn_e_33));
}
rn_fn_17("} data; };\n");
}
static int64_t rn_fn_59(int64_t rn_v_85, int64_t rn_v_86, int64_t rn_v_87) {
int64_t rn_e_0;
int64_t rn_e_1;
int64_t rn_e_2;
int64_t rn_e_3;
int64_t rn_e_4;
int64_t rn_e_5;
int64_t rn_e_6;
int64_t rn_e_7;
int64_t rn_e_8;
int64_t rn_e_9;
int64_t rn_e_10;
int64_t rn_e_11;
int64_t rn_e_12;
int64_t rn_e_13;
int64_t rn_e_14;
int64_t rn_e_15;
int64_t rn_e_16;
int64_t rn_e_17;
int64_t rn_e_18;
int64_t rn_e_19;
int64_t rn_e_20;
int64_t rn_e_21;
int64_t rn_e_22;
int64_t rn_e_23;
int64_t rn_e_24;
int64_t rn_e_25;
int64_t rn_e_26;
int64_t rn_e_27;
int64_t rn_e_28;
int64_t rn_e_29;
int64_t rn_e_30;
int64_t rn_e_31;
int64_t rn_e_32;
int64_t rn_e_33;
int64_t rn_e_34;
int64_t rn_e_35;
int64_t rn_e_36;
int64_t rn_e_37;
int64_t rn_e_38;
int64_t rn_e_39;
int64_t rn_e_40;
int64_t rn_e_41;
int64_t rn_e_42;
int64_t rn_e_43;
int64_t rn_e_44;
int64_t rn_e_45;
int64_t rn_e_46;
int64_t rn_v_88 = ((rn_e_0 = rn_v_85), (rn_e_1 = rn_v_86), rn_fn_52(rn_e_0, rn_e_1));
if ((_Bool)(((rn_e_2 = rn_v_88), (rn_e_3 = INT64_C(0)), rn_e_2 == rn_e_3))) {
((rn_e_4 = INT64_C(6)), (rn_e_5 = rn_v_85), rn_fn_1(rn_e_4, rn_e_5));
return INT64_C(0);
}
int64_t rn_v_89 = rn_fn_55(rn_v_88);
if ((_Bool)(((rn_e_6 = rn_v_17), (rn_e_7 = INT64_C(0)), rn_e_6 != rn_e_7))) {
return INT64_C(0);
}
int64_t rn_v_90 = ((rn_e_10 = (((rn_e_8 = rn_v_88), (rn_e_9 = INT64_C(1024)), rn_i64_sub(rn_e_8, rn_e_9)))), (rn_e_11 = INT64_C(6)), rn_i64_mul(rn_e_10, rn_e_11));
int64_t rn_v_91 = ((rn_e_16 = (((rn_e_14 = rn_array_get(rn_v_60, ((rn_e_12 = rn_v_90), (rn_e_13 = INT64_C(2)), rn_i64_add(rn_e_12, rn_e_13)))), (rn_e_15 = rn_v_89), rn_i64_add(rn_e_14, rn_e_15)))), (rn_e_17 = INT64_C(4)), rn_i64_mul(rn_e_16, rn_e_17));
int64_t rn_v_92 = rn_array_get(rn_v_61, ((rn_e_18 = rn_v_91), (rn_e_19 = INT64_C(2)), rn_i64_add(rn_e_18, rn_e_19)));
int64_t rn_v_93 = rn_array_get(rn_v_61, ((rn_e_20 = rn_v_91), (rn_e_21 = INT64_C(3)), rn_i64_add(rn_e_20, rn_e_21)));
int64_t rn_v_94 = rn_fn_54(rn_v_88);
if ((_Bool)(rn_v_94)) {
rn_fn_17("(");
rn_fn_56(rn_v_88);
rn_fn_17("){ .tag = INT64_C(");
}
else {
rn_fn_17("INT64_C(");
}
rn_fn_29(rn_v_89);
rn_fn_17(")");
if ((_Bool)(((rn_e_22 = rn_v_93), (rn_e_23 = INT64_C(0)), rn_e_22 != rn_e_23))) {
rn_fn_17(", .data.v");
rn_fn_29(rn_v_89);
rn_fn_17(" = { ");
}
int64_t rn_v_95 = rn_fn_15(INT64_C(40));
int64_t rn_v_96 = INT64_C(0);
if ((_Bool)(rn_v_95)) {
while ((_Bool)((((rn_e_24 = rn_v_17), (rn_e_25 = INT64_C(0)), rn_e_24 == rn_e_25) && ((rn_e_26 = rn_v_0.r_field_3), (rn_e_27 = INT64_C(41)), rn_e_26 != rn_e_27)))) {
if ((_Bool)(((rn_e_28 = rn_v_96), (rn_e_29 = rn_v_93), rn_e_28 >= rn_e_29))) {
rn_fn_2(INT64_C(9));
break;
}
int64_t rn_v_97 = rn_v_0.r_field_2;
int64_t rn_v_98 = ((rn_e_30 = INT64_C(1)), (rn_e_31 = rn_v_87), rn_fn_94(rn_e_30, rn_e_31));
((rn_e_32 = rn_array_get(rn_v_62, ((rn_e_35 = rn_v_92), (rn_e_36 = rn_v_96), rn_i64_add(rn_e_35, rn_e_36)))), (rn_e_33 = rn_v_98), (rn_e_34 = rn_v_97), rn_fn_40(rn_e_32, rn_e_33, rn_e_34));
rn_v_96 = ((rn_e_37 = rn_v_96), (rn_e_38 = INT64_C(1)), rn_i64_add(rn_e_37, rn_e_38));
int64_t rn_v_99 = rn_fn_15(INT64_C(44));
if ((_Bool)(((!rn_v_99) || ((rn_e_39 = rn_v_0.r_field_3), (rn_e_40 = INT64_C(41)), rn_e_39 == rn_e_40)))) {
break;
}
rn_fn_17(", ");
}
if ((_Bool)(((rn_e_41 = rn_v_96), (rn_e_42 = rn_v_93), rn_e_41 != rn_e_42))) {
rn_fn_2(INT64_C(9));
}
rn_fn_16(INT64_C(41));
}
else if ((_Bool)(((rn_e_43 = rn_v_93), (rn_e_44 = INT64_C(0)), rn_e_43 != rn_e_44))) {
rn_fn_2(INT64_C(9));
}
if ((_Bool)(((rn_e_45 = rn_v_93), (rn_e_46 = INT64_C(0)), rn_e_45 != rn_e_46))) {
rn_fn_17(" }");
}
if ((_Bool)(rn_v_94)) {
rn_fn_17(" }");
}
return rn_v_88;
rn_missing_return("bootstrap function");
return 0;
}
static void rn_fn_60(void) {
int64_t rn_e_0;
int64_t rn_e_1;
int64_t rn_e_2;
int64_t rn_e_3;
int64_t rn_e_4;
int64_t rn_e_5;
rn_fn_16(INT64_C(256));
rn_fn_16(INT64_C(123));
while ((_Bool)((((rn_e_0 = rn_v_0.r_field_3), (rn_e_1 = INT64_C(0)), rn_e_0 != rn_e_1) && ((rn_e_2 = rn_v_0.r_field_3), (rn_e_3 = INT64_C(125)), rn_e_2 != rn_e_3)))) {
rn_fn_12();
}
rn_fn_16(INT64_C(125));
if ((_Bool)(((rn_e_4 = rn_v_0.r_field_3), (rn_e_5 = INT64_C(59)), rn_e_4 == rn_e_5))) {
rn_fn_12();
}
}
static int64_t rn_fn_61(void) {
int64_t rn_v_85 = rn_fn_14("i64");
int64_t rn_v_86 = rn_fn_14("int");
int64_t rn_v_87 = rn_fn_14("bool");
int64_t rn_v_88 = rn_fn_14("str");
int64_t rn_v_89 = rn_fn_14("f64");
int64_t rn_v_90 = rn_fn_14("true");
int64_t rn_v_91 = rn_fn_14("false");
return ((((((rn_v_85 || rn_v_86) || rn_v_87) || rn_v_88) || rn_v_89) || rn_v_90) || rn_v_91);
rn_missing_return("bootstrap function");
return 0;
}
static void rn_fn_62(int64_t rn_v_85) {
rn_fn_17("rn_refs_");
rn_fn_29(rn_v_85);
}
static void rn_fn_63(int64_t rn_v_85) {
rn_fn_17("rn_hold_");
rn_fn_29(rn_v_85);
}
static void rn_fn_64(int64_t rn_v_85) {
rn_fn_17("rn_set_");
rn_fn_29(rn_v_85);
}
static void rn_fn_65(int64_t rn_v_85) {
int64_t rn_e_0;
int64_t rn_e_1;
int64_t rn_e_2;
int64_t rn_e_3;
int64_t rn_e_4;
int64_t rn_e_5;
int64_t rn_e_6;
int64_t rn_e_7;
rn_fn_17("static ");
((rn_e_0 = rn_v_16), (rn_e_1 = rn_v_85), rn_fn_74(rn_e_0, rn_e_1));
rn_fn_63(rn_v_85);
rn_fn_17("(");
((rn_e_2 = rn_v_16), (rn_e_3 = rn_v_85), rn_fn_74(rn_e_2, rn_e_3));
rn_fn_17("value) { ");
rn_fn_62(rn_v_85);
rn_fn_17("(&value, 1); return value; }\n");
rn_fn_17("static void ");
rn_fn_64(rn_v_85);
rn_fn_17("(");
((rn_e_4 = rn_v_16), (rn_e_5 = rn_v_85), rn_fn_74(rn_e_4, rn_e_5));
rn_fn_17("*slot, ");
((rn_e_6 = rn_v_16), (rn_e_7 = rn_v_85), rn_fn_74(rn_e_6, rn_e_7));
rn_fn_17("value) {\nvalue = ");
rn_fn_63(rn_v_85);
rn_fn_17("(value); ");
rn_fn_62(rn_v_85);
rn_fn_17("(slot, 0); *slot = value;\n}\n");
}
static void rn_fn_66(int64_t rn_v_85) {
int64_t rn_e_0;
int64_t rn_e_1;
rn_fn_17("static void ");
rn_fn_62(rn_v_85);
rn_fn_17("(");
((rn_e_0 = rn_v_16), (rn_e_1 = rn_v_85), rn_fn_74(rn_e_0, rn_e_1));
rn_fn_17("*value, int hold) {\n");
}
static void rn_fn_67(void) {
rn_fn_66(INT64_C(4));
rn_fn_17("if (hold) rn_array_retain(*value); else rn_array_release(*value);\n}\n");
rn_fn_65(INT64_C(4));
}
static void rn_fn_68(int64_t rn_v_85, int64_t rn_v_86, int64_t rn_v_87) {
int64_t rn_e_0;
int64_t rn_e_1;
int64_t rn_e_2;
int64_t rn_e_3;
int64_t rn_e_4;
int64_t rn_e_5;
int64_t rn_e_6;
int64_t rn_e_7;
int64_t rn_e_8;
int64_t rn_e_9;
int64_t rn_e_10;
int64_t rn_e_11;
int64_t rn_e_12;
int64_t rn_e_13;
int64_t rn_e_14;
int64_t rn_e_15;
rn_fn_66(rn_v_85);
int64_t rn_v_88 = INT64_C(0);
while ((_Bool)((((rn_e_0 = rn_v_88), (rn_e_1 = rn_v_87), rn_e_0 < rn_e_1) && ((rn_e_2 = rn_v_17), (rn_e_3 = INT64_C(0)), rn_e_2 == rn_e_3)))) {
int64_t rn_v_89 = ((rn_e_6 = (((rn_e_4 = rn_v_86), (rn_e_5 = rn_v_88), rn_i64_add(rn_e_4, rn_e_5)))), (rn_e_7 = INT64_C(3)), rn_i64_mul(rn_e_6, rn_e_7));
int64_t rn_v_90 = rn_array_get(rn_v_55, ((rn_e_8 = rn_v_89), (rn_e_9 = INT64_C(2)), rn_i64_add(rn_e_8, rn_e_9)));
if ((_Bool)(((rn_e_10 = rn_array_get(rn_v_67, rn_v_90)), (rn_e_11 = INT64_C(0)), rn_e_10 != rn_e_11))) {
rn_fn_62(rn_v_90);
rn_fn_17("(&value->");
rn_fn_25(((rn_e_12 = rn_v_86), (rn_e_13 = rn_v_88), rn_i64_add(rn_e_12, rn_e_13)));
rn_fn_17(", hold);\n");
}
rn_v_88 = ((rn_e_14 = rn_v_88), (rn_e_15 = INT64_C(1)), rn_i64_add(rn_e_14, rn_e_15));
}
rn_fn_17("}\n");
rn_fn_65(rn_v_85);
}
static void rn_fn_69(int64_t rn_v_85) {
int64_t rn_e_0;
int64_t rn_e_1;
int64_t rn_e_2;
int64_t rn_e_3;
int64_t rn_e_4;
int64_t rn_e_5;
int64_t rn_e_6;
int64_t rn_e_7;
int64_t rn_e_8;
int64_t rn_e_9;
int64_t rn_e_10;
int64_t rn_e_11;
int64_t rn_e_12;
int64_t rn_e_13;
int64_t rn_e_14;
int64_t rn_e_15;
int64_t rn_e_16;
int64_t rn_e_17;
int64_t rn_e_18;
int64_t rn_e_19;
int64_t rn_e_20;
int64_t rn_e_21;
int64_t rn_e_22;
int64_t rn_e_23;
int64_t rn_e_24;
int64_t rn_e_25;
int64_t rn_e_26;
int64_t rn_e_27;
int64_t rn_e_28;
int64_t rn_e_29;
int64_t rn_e_30;
int64_t rn_e_31;
int64_t rn_v_86 = ((rn_e_2 = (((rn_e_0 = rn_v_85), (rn_e_1 = INT64_C(1024)), rn_i64_sub(rn_e_0, rn_e_1)))), (rn_e_3 = INT64_C(6)), rn_i64_mul(rn_e_2, rn_e_3));
int64_t rn_v_87 = rn_array_get(rn_v_60, ((rn_e_4 = rn_v_86), (rn_e_5 = INT64_C(2)), rn_i64_add(rn_e_4, rn_e_5)));
int64_t rn_v_88 = rn_array_get(rn_v_60, ((rn_e_6 = rn_v_86), (rn_e_7 = INT64_C(3)), rn_i64_add(rn_e_6, rn_e_7)));
rn_fn_66(rn_v_85);
rn_fn_17("switch (value->tag) {\n");
int64_t rn_v_89 = INT64_C(0);
while ((_Bool)((((rn_e_8 = rn_v_89), (rn_e_9 = rn_v_88), rn_e_8 < rn_e_9) && ((rn_e_10 = rn_v_17), (rn_e_11 = INT64_C(0)), rn_e_10 == rn_e_11)))) {
int64_t rn_v_90 = ((rn_e_14 = (((rn_e_12 = rn_v_87), (rn_e_13 = rn_v_89), rn_i64_add(rn_e_12, rn_e_13)))), (rn_e_15 = INT64_C(4)), rn_i64_mul(rn_e_14, rn_e_15));
rn_fn_17("case ");
rn_fn_29(rn_v_89);
rn_fn_17(":\n");
int64_t rn_v_91 = INT64_C(0);
while ((_Bool)((((rn_e_16 = rn_v_91), (rn_e_17 = rn_array_get(rn_v_61, ((rn_e_18 = rn_v_90), (rn_e_19 = INT64_C(3)), rn_i64_add(rn_e_18, rn_e_19)))), rn_e_16 < rn_e_17) && ((rn_e_20 = rn_v_17), (rn_e_21 = INT64_C(0)), rn_e_20 == rn_e_21)))) {
if ((_Bool)(((rn_e_26 = rn_array_get(rn_v_62, ((rn_e_24 = rn_array_get(rn_v_61, ((rn_e_22 = rn_v_90), (rn_e_23 = INT64_C(2)), rn_i64_add(rn_e_22, rn_e_23)))), (rn_e_25 = rn_v_91), rn_i64_add(rn_e_24, rn_e_25)))), (rn_e_27 = INT64_C(4)), rn_e_26 == rn_e_27))) {
rn_fn_17("rn_refs_4(&value->data.v");
rn_fn_29(rn_v_89);
rn_fn_17(".f");
rn_fn_29(rn_v_91);
rn_fn_17(", hold);\n");
}
rn_v_91 = ((rn_e_28 = rn_v_91), (rn_e_29 = INT64_C(1)), rn_i64_add(rn_e_28, rn_e_29));
}
rn_fn_17("break;\n");
rn_v_89 = ((rn_e_30 = rn_v_89), (rn_e_31 = INT64_C(1)), rn_i64_add(rn_e_30, rn_e_31));
}
rn_fn_17("}\n}\n");
rn_fn_65(rn_v_85);
}
static void rn_fn_70(int64_t rn_v_85, int64_t rn_v_86) {
rn_fn_62(rn_v_86);
rn_fn_17("(&");
rn_fn_30(rn_v_85);
rn_fn_17(", 0);\n");
}
static void rn_fn_71(int64_t rn_v_85, int64_t rn_v_86) {
int64_t rn_e_0;
int64_t rn_e_1;
int64_t rn_v_87 = rn_v_16;
((rn_e_0 = rn_v_85), (rn_e_1 = rn_v_86), rn_fn_70(rn_e_0, rn_e_1));
rn_fn_102(rn_v_87);
}
static void rn_fn_72(int64_t rn_v_85) {
int64_t rn_e_0;
int64_t rn_e_1;
int64_t rn_e_2;
int64_t rn_e_3;
int64_t rn_e_4;
int64_t rn_e_5;
int64_t rn_e_6;
int64_t rn_e_7;
int64_t rn_e_8;
int64_t rn_e_9;
int64_t rn_e_10;
int64_t rn_e_11;
int64_t rn_e_12;
int64_t rn_e_13;
int64_t rn_e_14;
int64_t rn_e_15;
int64_t rn_e_16;
int64_t rn_e_17;
int64_t rn_e_18;
int64_t rn_e_19;
int64_t rn_e_20;
int64_t rn_e_21;
int64_t rn_e_22;
int64_t rn_e_23;
int64_t rn_e_24;
int64_t rn_e_25;
int64_t rn_e_26;
int64_t rn_e_27;
int64_t rn_e_28;
int64_t rn_e_29;
int64_t rn_e_30;
int64_t rn_e_31;
int64_t rn_e_32;
int64_t rn_e_33;
int64_t rn_e_34;
int64_t rn_e_35;
int64_t rn_e_36;
int64_t rn_e_37;
int64_t rn_e_38;
int64_t rn_e_39;
int64_t rn_e_40;
int64_t rn_e_41;
int64_t rn_e_42;
int64_t rn_e_43;
int64_t rn_e_44;
int64_t rn_e_45;
int64_t rn_e_46;
int64_t rn_e_47;
int64_t rn_e_48;
int64_t rn_e_49;
int64_t rn_e_50;
int64_t rn_e_51;
int64_t rn_e_52;
int64_t rn_e_53;
int64_t rn_e_54;
int64_t rn_e_55;
int64_t rn_e_56;
int64_t rn_e_57;
int64_t rn_e_58;
int64_t rn_e_59;
int64_t rn_e_60;
int64_t rn_e_61;
int64_t rn_e_62;
int64_t rn_e_63;
int64_t rn_e_64;
int64_t rn_e_65;
int64_t rn_e_66;
int64_t rn_e_67;
int64_t rn_e_68;
int64_t rn_e_69;
int64_t rn_e_70;
int64_t rn_e_71;
int64_t rn_e_72;
int64_t rn_e_73;
int64_t rn_e_74;
int64_t rn_e_75;
int64_t rn_e_76;
int64_t rn_e_77;
int64_t rn_e_78;
int64_t rn_e_79;
int64_t rn_e_80;
int64_t rn_e_81;
int64_t rn_e_82;
int64_t rn_e_83;
int64_t rn_e_84;
int64_t rn_e_85;
int64_t rn_e_86;
int64_t rn_e_87;
int64_t rn_e_88;
int64_t rn_e_89;
int64_t rn_e_90;
int64_t rn_e_91;
int64_t rn_e_92;
int64_t rn_e_93;
int64_t rn_e_94;
int64_t rn_e_95;
int64_t rn_e_96;
int64_t rn_e_97;
rn_fn_12();
if ((_Bool)(((rn_e_0 = rn_v_85), (rn_e_1 = INT64_C(2)), rn_e_0 == rn_e_1))) {
rn_fn_60();
return;
}
if ((_Bool)(((rn_e_2 = rn_v_0.r_field_3), (rn_e_3 = INT64_C(256)), rn_e_2 != rn_e_3))) {
rn_fn_2(INT64_C(2));
return;
}
int64_t rn_v_86 = rn_v_0.r_field_2;
int64_t rn_v_87 = rn_v_0.r_field_1;
int64_t rn_v_88 = ((rn_e_4 = rn_v_86), (rn_e_5 = rn_v_87), rn_fn_52(rn_e_4, rn_e_5));
int64_t rn_v_89 = ((rn_e_6 = rn_v_86), (rn_e_7 = rn_v_87), rn_fn_46(rn_e_6, rn_e_7));
int64_t rn_v_90 = rn_fn_61();
if ((_Bool)(((((rn_e_8 = rn_v_88), (rn_e_9 = INT64_C(0)), rn_e_8 != rn_e_9) || ((rn_e_10 = rn_v_89), (rn_e_11 = INT64_C(0)), rn_e_10 != rn_e_11)) || rn_v_90))) {
rn_fn_2(INT64_C(6));
return;
}
if ((_Bool)(((rn_e_12 = rn_v_68), (rn_e_13 = INT64_C(512)), rn_e_12 >= rn_e_13))) {
rn_fn_2(INT64_C(3));
return;
}
rn_fn_12();
rn_fn_16(INT64_C(123));
int64_t rn_v_91 = rn_v_69;
int64_t rn_v_92 = rn_v_63;
int64_t rn_v_93 = 0;
while ((_Bool)((((rn_e_14 = rn_v_17), (rn_e_15 = INT64_C(0)), rn_e_14 == rn_e_15) && ((rn_e_16 = rn_v_0.r_field_3), (rn_e_17 = INT64_C(125)), rn_e_16 != rn_e_17)))) {
if ((_Bool)(((rn_e_18 = rn_v_0.r_field_3), (rn_e_19 = INT64_C(256)), rn_e_18 != rn_e_19))) {
rn_fn_2(INT64_C(2));
break;
}
int64_t rn_v_94 = ((rn_e_20 = rn_v_69), (rn_e_21 = rn_v_91), rn_i64_sub(rn_e_20, rn_e_21));
if ((_Bool)((((rn_e_22 = rn_v_94), (rn_e_23 = INT64_C(64)), rn_e_22 >= rn_e_23) || ((rn_e_24 = rn_v_69), (rn_e_25 = INT64_C(4096)), rn_e_24 >= rn_e_25)))) {
rn_fn_2(INT64_C(3));
break;
}
int64_t rn_v_95 = ((rn_e_26 = rn_v_91), (rn_e_27 = rn_v_94), (rn_e_28 = rn_v_0.r_field_2), (rn_e_29 = rn_v_0.r_field_1), rn_fn_53(rn_e_26, rn_e_27, rn_e_28, rn_e_29));
if ((_Bool)(((rn_e_30 = rn_v_95), (rn_e_31 = INT64_C(0)), rn_e_30 >= rn_e_31))) {
rn_fn_2(INT64_C(6));
break;
}
int64_t rn_v_96 = ((rn_e_32 = rn_v_69), (rn_e_33 = INT64_C(4)), rn_i64_mul(rn_e_32, rn_e_33));
rn_array_set(rn_v_61, rn_v_96, rn_v_0.r_field_2);
rn_array_set(rn_v_61, ((rn_e_34 = rn_v_96), (rn_e_35 = INT64_C(1)), rn_i64_add(rn_e_34, rn_e_35)), rn_v_0.r_field_1);
int64_t rn_v_97 = rn_v_63;
rn_array_set(rn_v_61, ((rn_e_36 = rn_v_96), (rn_e_37 = INT64_C(2)), rn_i64_add(rn_e_36, rn_e_37)), rn_v_97);
rn_v_69 = ((rn_e_38 = rn_v_69), (rn_e_39 = INT64_C(1)), rn_i64_add(rn_e_38, rn_e_39));
rn_fn_12();
int64_t rn_v_98 = rn_fn_15(INT64_C(40));
if ((_Bool)(rn_v_98)) {
while ((_Bool)((((rn_e_40 = rn_v_17), (rn_e_41 = INT64_C(0)), rn_e_40 == rn_e_41) && ((rn_e_42 = rn_v_0.r_field_3), (rn_e_43 = INT64_C(41)), rn_e_42 != rn_e_43)))) {
if ((_Bool)((((rn_e_44 = rn_v_63), (rn_e_45 = INT64_C(32768)), rn_e_44 >= rn_e_45) || ((rn_e_48 = ((rn_e_46 = rn_v_63), (rn_e_47 = rn_v_97), rn_i64_sub(rn_e_46, rn_e_47))), (rn_e_49 = INT64_C(8)), rn_e_48 >= rn_e_49)))) {
rn_fn_2(INT64_C(3));
break;
}
int64_t rn_v_99 = rn_v_0.r_field_2;
int64_t rn_v_100 = rn_fn_111();
int64_t rn_v_101 = rn_fn_54(rn_v_100);
if ((_Bool)((((((rn_e_50 = rn_v_100), (rn_e_51 = INT64_C(16)), rn_e_50 > rn_e_51) && ((rn_e_52 = rn_v_100), (rn_e_53 = INT64_C(1024)), rn_e_52 < rn_e_53))) || rn_v_101))) {
((rn_e_54 = INT64_C(7)), (rn_e_55 = rn_v_99), rn_fn_1(rn_e_54, rn_e_55));
}
if ((_Bool)(((rn_e_56 = rn_v_17), (rn_e_57 = INT64_C(0)), rn_e_56 != rn_e_57))) {
break;
}
if ((_Bool)(((rn_e_58 = rn_v_100), (rn_e_59 = INT64_C(4)), rn_e_58 == rn_e_59))) {
rn_v_93 = 1;
}
rn_array_set(rn_v_62, rn_v_63, rn_v_100);
rn_v_63 = ((rn_e_60 = rn_v_63), (rn_e_61 = INT64_C(1)), rn_i64_add(rn_e_60, rn_e_61));
int64_t rn_v_102 = rn_fn_15(INT64_C(44));
if ((_Bool)((!rn_v_102))) {
break;
}
}
rn_fn_16(INT64_C(41));
}
rn_array_set(rn_v_61, ((rn_e_62 = rn_v_96), (rn_e_63 = INT64_C(3)), rn_i64_add(rn_e_62, rn_e_63)), ((rn_e_64 = rn_v_63), (rn_e_65 = rn_v_97), rn_i64_sub(rn_e_64, rn_e_65)));
int64_t rn_v_99 = rn_fn_15(INT64_C(44));
if ((_Bool)((!rn_v_99))) {
break;
}
}
if ((_Bool)(((rn_e_66 = rn_v_69), (rn_e_67 = rn_v_91), rn_e_66 == rn_e_67))) {
rn_fn_2(INT64_C(9));
}
rn_fn_16(INT64_C(125));
if ((_Bool)(((rn_e_68 = rn_v_0.r_field_3), (rn_e_69 = INT64_C(59)), rn_e_68 == rn_e_69))) {
rn_fn_12();
}
if ((_Bool)(((rn_e_70 = rn_v_17), (rn_e_71 = INT64_C(0)), rn_e_70 == rn_e_71))) {
rn_v_68 = ((rn_e_72 = rn_v_68), (rn_e_73 = INT64_C(1)), rn_i64_add(rn_e_72, rn_e_73));
int64_t rn_v_94 = ((rn_e_74 = rn_v_68), (rn_e_75 = INT64_C(6)), rn_i64_mul(rn_e_74, rn_e_75));
rn_array_set(rn_v_60, rn_v_94, rn_v_86);
rn_array_set(rn_v_60, ((rn_e_76 = rn_v_94), (rn_e_77 = INT64_C(1)), rn_i64_add(rn_e_76, rn_e_77)), rn_v_87);
rn_array_set(rn_v_60, ((rn_e_78 = rn_v_94), (rn_e_79 = INT64_C(2)), rn_i64_add(rn_e_78, rn_e_79)), rn_v_91);
rn_array_set(rn_v_60, ((rn_e_80 = rn_v_94), (rn_e_81 = INT64_C(3)), rn_i64_add(rn_e_80, rn_e_81)), ((rn_e_82 = rn_v_69), (rn_e_83 = rn_v_91), rn_i64_sub(rn_e_82, rn_e_83)));
int64_t rn_v_95 = ((rn_e_84 = rn_v_63), (rn_e_85 = rn_v_92), rn_i64_sub(rn_e_84, rn_e_85));
rn_array_set(rn_v_60, ((rn_e_86 = rn_v_94), (rn_e_87 = INT64_C(5)), rn_i64_add(rn_e_86, rn_e_87)), ((rn_e_88 = INT64_C(1)), (rn_e_89 = rn_v_95), rn_i64_add(rn_e_88, rn_e_89)));
rn_array_set(rn_v_60, ((rn_e_90 = rn_v_94), (rn_e_91 = INT64_C(4)), rn_i64_add(rn_e_90, rn_e_91)), INT64_C(0));
if ((_Bool)(((rn_e_92 = rn_v_95), (rn_e_93 = INT64_C(0)), rn_e_92 != rn_e_93))) {
rn_array_set(rn_v_60, ((rn_e_94 = rn_v_94), (rn_e_95 = INT64_C(4)), rn_i64_add(rn_e_94, rn_e_95)), INT64_C(1));
int64_t rn_v_96 = ((rn_e_96 = rn_v_68), (rn_e_97 = INT64_C(1024)), rn_i64_add(rn_e_96, rn_e_97));
rn_fn_58(rn_v_96);
if ((_Bool)(rn_v_93)) {
rn_array_set(rn_v_67, rn_v_96, INT64_C(1));
rn_fn_69(rn_v_96);
}
}
}
}
static void rn_fn_73(int64_t rn_v_85, int64_t rn_v_86) {
int64_t rn_e_0;
int64_t rn_e_1;
int64_t rn_e_2;
int64_t rn_e_3;
int64_t rn_e_4;
int64_t rn_e_5;
int64_t rn_e_6;
int64_t rn_e_7;
int64_t rn_e_8;
int64_t rn_e_9;
int64_t rn_e_10;
int64_t rn_e_11;
int64_t rn_e_12;
int64_t rn_e_13;
int64_t rn_e_14;
int64_t rn_e_15;
int64_t rn_e_16;
int64_t rn_e_17;
int64_t rn_e_18;
int64_t rn_e_19;
int64_t rn_e_20;
int64_t rn_e_21;
int64_t rn_e_22;
int64_t rn_e_23;
int64_t rn_e_24;
int64_t rn_e_25;
int64_t rn_e_26;
int64_t rn_e_27;
int64_t rn_e_28;
int64_t rn_e_29;
int64_t rn_e_30;
int64_t rn_e_31;
int64_t rn_e_32;
int64_t rn_e_33;
int64_t rn_e_34;
int64_t rn_e_35;
int64_t rn_e_36;
int64_t rn_e_37;
int64_t rn_e_38;
int64_t rn_e_39;
int64_t rn_e_40;
int64_t rn_e_41;
int64_t rn_e_42;
int64_t rn_e_43;
int64_t rn_e_44;
int64_t rn_e_45;
int64_t rn_e_46;
int64_t rn_e_47;
int64_t rn_e_48;
int64_t rn_e_49;
int64_t rn_e_50;
int64_t rn_e_51;
int64_t rn_e_52;
int64_t rn_e_53;
int64_t rn_e_54;
int64_t rn_e_55;
int64_t rn_e_56;
int64_t rn_e_57;
int64_t rn_e_58;
int64_t rn_e_59;
int64_t rn_e_60;
int64_t rn_e_61;
int64_t rn_e_62;
int64_t rn_e_63;
int64_t rn_e_64;
int64_t rn_e_65;
int64_t rn_e_66;
int64_t rn_e_67;
int64_t rn_e_68;
int64_t rn_e_69;
int64_t rn_e_70;
int64_t rn_e_71;
int64_t rn_e_72;
int64_t rn_e_73;
int64_t rn_e_74;
int64_t rn_e_75;
int64_t rn_e_76;
int64_t rn_e_77;
int64_t rn_e_78;
int64_t rn_e_79;
int64_t rn_e_80;
int64_t rn_e_81;
int64_t rn_e_82;
int64_t rn_e_83;
int64_t rn_e_84;
int64_t rn_e_85;
int64_t rn_e_86;
int64_t rn_e_87;
int64_t rn_e_88;
int64_t rn_e_89;
int64_t rn_e_90;
int64_t rn_e_91;
int64_t rn_e_92;
int64_t rn_e_93;
int64_t rn_e_94;
int64_t rn_e_95;
int64_t rn_e_96;
int64_t rn_e_97;
int64_t rn_e_98;
int64_t rn_e_99;
int64_t rn_e_100;
int64_t rn_e_101;
int64_t rn_e_102;
int64_t rn_e_103;
int64_t rn_e_104;
int64_t rn_e_105;
int64_t rn_e_106;
int64_t rn_e_107;
int64_t rn_e_108;
int64_t rn_e_109;
int64_t rn_e_110;
int64_t rn_e_111;
int64_t rn_e_112;
int64_t rn_e_113;
int64_t rn_e_114;
int64_t rn_e_115;
int64_t rn_e_116;
int64_t rn_e_117;
int64_t rn_e_118;
int64_t rn_e_119;
int64_t rn_e_120;
rn_fn_12();
if ((_Bool)(((rn_e_0 = rn_v_85), (rn_e_1 = INT64_C(2)), rn_e_0 == rn_e_1))) {
rn_fn_60();
return;
}
if ((_Bool)(((rn_e_2 = rn_v_0.r_field_3), (rn_e_3 = INT64_C(256)), rn_e_2 != rn_e_3))) {
rn_fn_2(INT64_C(2));
return;
}
int64_t rn_v_87 = rn_v_0.r_field_2;
int64_t rn_v_88 = rn_v_0.r_field_1;
int64_t rn_v_89 = ((rn_e_4 = rn_v_87), (rn_e_5 = rn_v_88), rn_fn_46(rn_e_4, rn_e_5));
int64_t rn_v_90 = ((rn_e_6 = rn_v_87), (rn_e_7 = rn_v_88), rn_fn_52(rn_e_6, rn_e_7));
int64_t rn_v_91 = rn_fn_61();
if ((_Bool)(((((rn_e_8 = rn_v_89), (rn_e_9 = INT64_C(0)), rn_e_8 != rn_e_9) || ((rn_e_10 = rn_v_90), (rn_e_11 = INT64_C(0)), rn_e_10 != rn_e_11)) || rn_v_91))) {
rn_fn_2(INT64_C(6));
return;
}
if ((_Bool)(((rn_e_12 = rn_v_57), (rn_e_13 = INT64_C(512)), rn_e_12 >= rn_e_13))) {
rn_fn_2(INT64_C(3));
return;
}
rn_fn_48(((rn_e_14 = rn_v_57), (rn_e_15 = INT64_C(17)), rn_i64_add(rn_e_14, rn_e_15)));
rn_fn_12();
rn_fn_16(INT64_C(123));
rn_fn_17(" {\n");
int64_t rn_v_92 = rn_v_58;
int64_t rn_v_93 = INT64_C(0);
int64_t rn_v_94 = INT64_C(0);
int64_t rn_v_95 = 0;
while ((_Bool)((((rn_e_16 = rn_v_17), (rn_e_17 = INT64_C(0)), rn_e_16 == rn_e_17) && ((rn_e_18 = rn_v_0.r_field_3), (rn_e_19 = INT64_C(125)), rn_e_18 != rn_e_19)))) {
int64_t rn_v_96 = rn_v_0.r_field_2;
int64_t rn_v_97 = rn_v_0.r_field_1;
int64_t rn_v_98 = ((rn_e_20 = rn_v_58), (rn_e_21 = rn_v_92), rn_i64_sub(rn_e_20, rn_e_21));
if ((_Bool)((((rn_e_22 = rn_v_98), (rn_e_23 = INT64_C(64)), rn_e_22 >= rn_e_23) || ((rn_e_24 = rn_v_58), (rn_e_25 = INT64_C(4096)), rn_e_24 >= rn_e_25)))) {
rn_fn_2(INT64_C(3));
break;
}
int64_t rn_v_99 = ((rn_e_26 = rn_v_92), (rn_e_27 = rn_v_98), (rn_e_28 = rn_v_96), (rn_e_29 = rn_v_97), rn_fn_47(rn_e_26, rn_e_27, rn_e_28, rn_e_29));
if ((_Bool)(((rn_e_30 = rn_v_99), (rn_e_31 = INT64_C(0)), rn_e_30 >= rn_e_31))) {
rn_fn_2(INT64_C(6));
break;
}
int64_t rn_v_100 = rn_v_16;
rn_fn_16(INT64_C(256));
rn_fn_25(rn_v_58);
rn_fn_16(INT64_C(58));
int64_t rn_v_101 = rn_fn_111();
if ((_Bool)(((rn_e_32 = rn_v_17), (rn_e_33 = INT64_C(0)), rn_e_32 != rn_e_33))) {
break;
}
if ((_Bool)(((((rn_v_86 && ((rn_e_34 = rn_v_101), (rn_e_35 = INT64_C(1)), rn_e_34 != rn_e_35)) && ((rn_e_36 = rn_v_101), (rn_e_37 = INT64_C(2)), rn_e_36 != rn_e_37)) && ((rn_e_38 = rn_v_101), (rn_e_39 = INT64_C(6)), rn_e_38 != rn_e_39)) && (!rn_fn_34(rn_v_101))))) {
((rn_e_40 = INT64_C(17)), (rn_e_41 = rn_v_96), rn_fn_1(rn_e_40, rn_e_41));
break;
}
if ((_Bool)(((rn_e_42 = rn_array_get(rn_v_67, rn_v_101)), (rn_e_43 = INT64_C(0)), rn_e_42 != rn_e_43))) {
rn_v_95 = 1;
}
if ((_Bool)((((rn_e_44 = rn_v_101), (rn_e_45 = INT64_C(16)), rn_e_44 > rn_e_45) && ((rn_e_46 = rn_v_101), (rn_e_47 = INT64_C(1024)), rn_e_46 < rn_e_47)))) {
int64_t rn_v_102 = ((rn_e_50 = (((rn_e_48 = rn_v_101), (rn_e_49 = INT64_C(16)), rn_i64_sub(rn_e_48, rn_e_49)))), (rn_e_51 = INT64_C(6)), rn_i64_mul(rn_e_50, rn_e_51));
rn_v_93 = ((rn_e_52 = rn_v_93), (rn_e_53 = rn_array_get(rn_v_53, ((rn_e_54 = rn_v_102), (rn_e_55 = INT64_C(4)), rn_i64_add(rn_e_54, rn_e_55)))), rn_i64_add(rn_e_52, rn_e_53));
int64_t rn_v_103 = ((rn_e_58 = rn_array_get(rn_v_53, ((rn_e_56 = rn_v_102), (rn_e_57 = INT64_C(5)), rn_i64_add(rn_e_56, rn_e_57)))), (rn_e_59 = INT64_C(1)), rn_i64_add(rn_e_58, rn_e_59));
if ((_Bool)(((rn_e_60 = rn_v_103), (rn_e_61 = rn_v_94), rn_e_60 > rn_e_61))) {
rn_v_94 = rn_v_103;
}
}
else if ((_Bool)(((rn_e_62 = rn_v_101), (rn_e_63 = INT64_C(1024)), rn_e_62 > rn_e_63))) {
rn_v_93 = ((rn_e_64 = rn_v_93), (rn_e_65 = rn_array_get(rn_v_60, ((rn_e_70 = ((rn_e_68 = (((rn_e_66 = rn_v_101), (rn_e_67 = INT64_C(1024)), rn_i64_sub(rn_e_66, rn_e_67)))), (rn_e_69 = INT64_C(6)), rn_i64_mul(rn_e_68, rn_e_69))), (rn_e_71 = INT64_C(5)), rn_i64_add(rn_e_70, rn_e_71)))), rn_i64_add(rn_e_64, rn_e_65));
}
else {
rn_v_93 = ((rn_e_72 = rn_v_93), (rn_e_73 = INT64_C(1)), rn_i64_add(rn_e_72, rn_e_73));
}
if ((_Bool)((((rn_e_74 = rn_v_93), (rn_e_75 = INT64_C(256)), rn_e_74 > rn_e_75) || ((rn_e_76 = rn_v_94), (rn_e_77 = INT64_C(16)), rn_e_76 > rn_e_77)))) {
((rn_e_78 = INT64_C(3)), (rn_e_79 = rn_v_96), rn_fn_1(rn_e_78, rn_e_79));
break;
}
((rn_e_80 = rn_v_100), (rn_e_81 = rn_v_101), rn_fn_74(rn_e_80, rn_e_81));
rn_fn_17(";\n");
int64_t rn_v_102 = ((rn_e_82 = rn_v_58), (rn_e_83 = INT64_C(3)), rn_i64_mul(rn_e_82, rn_e_83));
rn_array_set(rn_v_55, rn_v_102, rn_v_96);
rn_array_set(rn_v_55, ((rn_e_84 = rn_v_102), (rn_e_85 = INT64_C(1)), rn_i64_add(rn_e_84, rn_e_85)), rn_v_97);
rn_array_set(rn_v_55, ((rn_e_86 = rn_v_102), (rn_e_87 = INT64_C(2)), rn_i64_add(rn_e_86, rn_e_87)), rn_v_101);
rn_v_58 = ((rn_e_88 = rn_v_58), (rn_e_89 = INT64_C(1)), rn_i64_add(rn_e_88, rn_e_89));
int64_t rn_v_103 = rn_fn_15(INT64_C(44));
if ((_Bool)((!rn_v_103))) {
break;
}
}
if ((_Bool)(((rn_e_90 = rn_v_58), (rn_e_91 = rn_v_92), rn_e_90 == rn_e_91))) {
rn_fn_2(INT64_C(9));
}
rn_fn_16(INT64_C(125));
rn_fn_17("};\n");
if ((_Bool)(((rn_e_92 = rn_v_0.r_field_3), (rn_e_93 = INT64_C(59)), rn_e_92 == rn_e_93))) {
rn_fn_12();
}
if ((_Bool)(((rn_e_94 = rn_v_17), (rn_e_95 = INT64_C(0)), rn_e_94 == rn_e_95))) {
rn_v_57 = ((rn_e_96 = rn_v_57), (rn_e_97 = INT64_C(1)), rn_i64_add(rn_e_96, rn_e_97));
if ((_Bool)(rn_v_86)) {
rn_array_set(rn_v_54, ((rn_e_98 = rn_v_57), (rn_e_99 = INT64_C(16)), rn_i64_add(rn_e_98, rn_e_99)), INT64_C(1));
}
int64_t rn_v_96 = ((rn_e_100 = rn_v_57), (rn_e_101 = INT64_C(6)), rn_i64_mul(rn_e_100, rn_e_101));
rn_array_set(rn_v_53, rn_v_96, rn_v_87);
rn_array_set(rn_v_53, ((rn_e_102 = rn_v_96), (rn_e_103 = INT64_C(1)), rn_i64_add(rn_e_102, rn_e_103)), rn_v_88);
rn_array_set(rn_v_53, ((rn_e_104 = rn_v_96), (rn_e_105 = INT64_C(2)), rn_i64_add(rn_e_104, rn_e_105)), rn_v_92);
rn_array_set(rn_v_53, ((rn_e_106 = rn_v_96), (rn_e_107 = INT64_C(3)), rn_i64_add(rn_e_106, rn_e_107)), ((rn_e_108 = rn_v_58), (rn_e_109 = rn_v_92), rn_i64_sub(rn_e_108, rn_e_109)));
rn_array_set(rn_v_53, ((rn_e_110 = rn_v_96), (rn_e_111 = INT64_C(4)), rn_i64_add(rn_e_110, rn_e_111)), rn_v_93);
rn_array_set(rn_v_53, ((rn_e_112 = rn_v_96), (rn_e_113 = INT64_C(5)), rn_i64_add(rn_e_112, rn_e_113)), rn_v_94);
if ((_Bool)(rn_v_95)) {
int64_t rn_v_97 = ((rn_e_114 = rn_v_57), (rn_e_115 = INT64_C(16)), rn_i64_add(rn_e_114, rn_e_115));
rn_array_set(rn_v_67, rn_v_97, INT64_C(1));
((rn_e_116 = rn_v_97), (rn_e_117 = rn_v_92), (rn_e_118 = ((rn_e_119 = rn_v_58), (rn_e_120 = rn_v_92), rn_i64_sub(rn_e_119, rn_e_120))), rn_fn_68(rn_e_116, rn_e_117, rn_e_118));
}
}
}
static void rn_fn_74(int64_t rn_v_85, int64_t rn_v_86) {
int64_t rn_e_0;
int64_t rn_e_1;
int64_t rn_e_2;
int64_t rn_e_3;
int64_t rn_e_4;
int64_t rn_e_5;
int64_t rn_e_6;
int64_t rn_e_7;
int64_t rn_e_8;
int64_t rn_e_9;
int64_t rn_e_10;
const char *rn_e_11;
int64_t rn_e_12;
int64_t rn_e_13;
int64_t rn_e_14;
const char *rn_e_15;
int64_t rn_e_16;
int64_t rn_e_17;
int64_t rn_e_18;
const char *rn_e_19;
int64_t rn_e_20;
int64_t rn_e_21;
int64_t rn_e_22;
const char *rn_e_23;
int64_t rn_e_24;
int64_t rn_e_25;
int64_t rn_e_26;
const char *rn_e_27;
int64_t rn_e_28;
const char *rn_e_29;
int64_t rn_v_87 = rn_fn_54(rn_v_86);
if ((_Bool)(rn_v_87)) {
int64_t rn_v_88 = rn_v_16;
rn_fn_56(rn_v_86);
rn_fn_17(" ");
((rn_e_0 = rn_v_85), (rn_e_1 = rn_v_88), rn_fn_88(rn_e_0, rn_e_1));
}
else if ((_Bool)((((rn_e_2 = rn_v_86), (rn_e_3 = INT64_C(16)), rn_e_2 > rn_e_3) && ((rn_e_4 = rn_v_86), (rn_e_5 = INT64_C(1024)), rn_e_4 < rn_e_5)))) {
((rn_e_6 = rn_v_85), (rn_e_7 = rn_v_86), rn_fn_49(rn_e_6, rn_e_7));
}
else if ((_Bool)(((rn_e_8 = rn_v_86), (rn_e_9 = INT64_C(4)), rn_e_8 == rn_e_9))) {
((rn_e_10 = rn_v_85), (rn_e_11 = "rn_i64_array *"), rn_fn_21(rn_e_10, rn_e_11));
}
else if ((_Bool)(((rn_e_12 = rn_v_86), (rn_e_13 = INT64_C(7)), rn_e_12 == rn_e_13))) {
((rn_e_14 = rn_v_85), (rn_e_15 = "rn_frozen_i64 "), rn_fn_21(rn_e_14, rn_e_15));
}
else if ((_Bool)(((rn_e_16 = rn_v_86), (rn_e_17 = INT64_C(3)), rn_e_16 == rn_e_17))) {
((rn_e_18 = rn_v_85), (rn_e_19 = "const char *"), rn_fn_21(rn_e_18, rn_e_19));
}
else if ((_Bool)(((rn_e_20 = rn_v_86), (rn_e_21 = INT64_C(6)), rn_e_20 == rn_e_21))) {
((rn_e_22 = rn_v_85), (rn_e_23 = "double "), rn_fn_21(rn_e_22, rn_e_23));
}
else if ((_Bool)(((rn_e_24 = rn_v_86), (rn_e_25 = INT64_C(0)), rn_e_24 == rn_e_25))) {
((rn_e_26 = rn_v_85), (rn_e_27 = "void "), rn_fn_21(rn_e_26, rn_e_27));
}
else {
((rn_e_28 = rn_v_85), (rn_e_29 = "int64_t "), rn_fn_21(rn_e_28, rn_e_29));
}
}
static int64_t rn_fn_75(int64_t rn_v_85) {
int64_t rn_e_0;
int64_t rn_e_1;
int64_t rn_e_2;
int64_t rn_e_3;
int64_t rn_e_4;
int64_t rn_e_5;
int64_t rn_e_6;
int64_t rn_e_7;
int64_t rn_e_8;
int64_t rn_e_9;
int64_t rn_e_10;
int64_t rn_e_11;
int64_t rn_e_12;
int64_t rn_e_13;
int64_t rn_e_14;
int64_t rn_e_15;
int64_t rn_e_16;
int64_t rn_e_17;
int64_t rn_e_18;
int64_t rn_e_19;
if ((_Bool)(((rn_e_0 = rn_v_85), (rn_e_1 = INT64_C(265)), rn_e_0 == rn_e_1))) {
return INT64_C(1);
}
if ((_Bool)(((rn_e_2 = rn_v_85), (rn_e_3 = INT64_C(264)), rn_e_2 == rn_e_3))) {
return INT64_C(2);
}
if ((_Bool)(((((rn_e_4 = rn_v_85), (rn_e_5 = INT64_C(60)), rn_e_4 == rn_e_5) || ((rn_e_6 = rn_v_85), (rn_e_7 = INT64_C(62)), rn_e_6 == rn_e_7)) || ((((rn_e_8 = rn_v_85), (rn_e_9 = INT64_C(260)), rn_e_8 >= rn_e_9) && ((rn_e_10 = rn_v_85), (rn_e_11 = INT64_C(263)), rn_e_10 <= rn_e_11)))))) {
return INT64_C(3);
}
if ((_Bool)((((rn_e_12 = rn_v_85), (rn_e_13 = INT64_C(43)), rn_e_12 == rn_e_13) || ((rn_e_14 = rn_v_85), (rn_e_15 = INT64_C(45)), rn_e_14 == rn_e_15)))) {
return INT64_C(4);
}
if ((_Bool)((((rn_e_16 = rn_v_85), (rn_e_17 = INT64_C(42)), rn_e_16 == rn_e_17) || ((rn_e_18 = rn_v_85), (rn_e_19 = INT64_C(47)), rn_e_18 == rn_e_19)))) {
return INT64_C(5);
}
return INT64_C(0);
rn_missing_return("bootstrap function");
return 0;
}
static int64_t rn_fn_76(int64_t rn_v_85) {
int64_t rn_e_0;
int64_t rn_e_1;
int64_t rn_e_2;
int64_t rn_e_3;
int64_t rn_e_4;
int64_t rn_e_5;
return (((((rn_e_0 = rn_v_85), (rn_e_1 = INT64_C(1)), rn_e_0 >= rn_e_1) && ((rn_e_2 = rn_v_85), (rn_e_3 = INT64_C(3)), rn_e_2 <= rn_e_3))) || ((rn_e_4 = rn_v_85), (rn_e_5 = INT64_C(1024)), rn_e_4 > rn_e_5));
rn_missing_return("bootstrap function");
return 0;
}
static void rn_fn_77(int64_t rn_v_85) {
rn_fn_17("rn_match_");
rn_fn_29(rn_v_85);
}
static void rn_fn_78(int64_t rn_v_85, int64_t rn_v_86, int64_t rn_v_87, int64_t rn_v_88, int64_t rn_v_89) {
int64_t rn_e_0;
int64_t rn_e_1;
int64_t rn_e_2;
int64_t rn_e_3;
int64_t rn_e_4;
int64_t rn_e_5;
int64_t rn_e_6;
int64_t rn_e_7;
int64_t rn_e_8;
int64_t rn_e_9;
int64_t rn_e_10;
int64_t rn_e_11;
int64_t rn_e_12;
int64_t rn_e_13;
int64_t rn_e_14;
int64_t rn_e_15;
int64_t rn_e_16;
int64_t rn_e_17;
int64_t rn_e_18;
int64_t rn_e_19;
int64_t rn_e_20;
int64_t rn_e_21;
int64_t rn_e_22;
int64_t rn_e_23;
int64_t rn_e_24;
int64_t rn_e_25;
int64_t rn_e_26;
int64_t rn_e_27;
int64_t rn_e_28;
int64_t rn_e_29;
int64_t rn_e_30;
int64_t rn_e_31;
int64_t rn_e_32;
int64_t rn_e_33;
if ((_Bool)(((rn_e_0 = rn_v_17), (rn_e_1 = INT64_C(0)), rn_e_0 != rn_e_1))) {
return;
}
int64_t rn_v_90 = INT64_C(0);
rn_v_90 = rn_v_85;
while ((_Bool)(((rn_e_2 = rn_v_90), (rn_e_3 = rn_v_71), rn_e_2 < rn_e_3))) {
int64_t rn_v_91 = rn_array_get(rn_v_70, ((rn_e_4 = rn_v_90), (rn_e_5 = INT64_C(2)), rn_i64_mul(rn_e_4, rn_e_5)));
int64_t rn_v_92 = ((rn_e_6 = rn_v_91), (rn_e_7 = rn_v_87), rn_e_6 == rn_e_7);
if ((_Bool)(((rn_e_8 = rn_v_86), (rn_e_9 = INT64_C(3)), rn_e_8 == rn_e_9))) {
rn_v_92 = ((rn_e_10 = rn_v_87), (rn_e_11 = rn_v_88), (rn_e_12 = rn_v_91), (rn_e_13 = rn_array_get(rn_v_70, ((rn_e_16 = ((rn_e_14 = rn_v_90), (rn_e_15 = INT64_C(2)), rn_i64_mul(rn_e_14, rn_e_15))), (rn_e_17 = INT64_C(1)), rn_i64_add(rn_e_16, rn_e_17)))), rn_fn_26(rn_e_10, rn_e_11, rn_e_12, rn_e_13));
}
if ((_Bool)(rn_v_92)) {
((rn_e_18 = INT64_C(6)), (rn_e_19 = rn_v_89), rn_fn_1(rn_e_18, rn_e_19));
return;
}
rn_v_90 = ((rn_e_20 = rn_v_90), (rn_e_21 = INT64_C(1)), rn_i64_add(rn_e_20, rn_e_21));
}
if ((_Bool)(((rn_e_22 = rn_v_71), (rn_e_23 = INT64_C(4096)), rn_e_22 >= rn_e_23))) {
((rn_e_24 = INT64_C(3)), (rn_e_25 = rn_v_89), rn_fn_1(rn_e_24, rn_e_25));
return;
}
rn_array_set(rn_v_70, ((rn_e_26 = rn_v_71), (rn_e_27 = INT64_C(2)), rn_i64_mul(rn_e_26, rn_e_27)), rn_v_87);
rn_array_set(rn_v_70, ((rn_e_30 = ((rn_e_28 = rn_v_71), (rn_e_29 = INT64_C(2)), rn_i64_mul(rn_e_28, rn_e_29))), (rn_e_31 = INT64_C(1)), rn_i64_add(rn_e_30, rn_e_31)), rn_v_88);
rn_v_71 = ((rn_e_32 = rn_v_71), (rn_e_33 = INT64_C(1)), rn_i64_add(rn_e_32, rn_e_33));
}
static void rn_fn_79(int64_t rn_v_85, int64_t rn_v_86, int64_t rn_v_87, int64_t rn_v_88) {
int64_t rn_e_0;
int64_t rn_e_1;
int64_t rn_e_2;
int64_t rn_e_3;
int64_t rn_e_4;
int64_t rn_e_5;
int64_t rn_e_6;
int64_t rn_e_7;
int64_t rn_e_8;
int64_t rn_e_9;
int64_t rn_e_10;
int64_t rn_e_11;
int64_t rn_e_12;
int64_t rn_e_13;
int64_t rn_e_14;
int64_t rn_e_15;
int64_t rn_e_16;
int64_t rn_e_17;
int64_t rn_e_18;
int64_t rn_e_19;
int64_t rn_e_20;
if ((_Bool)(((rn_e_0 = rn_v_0.r_field_3), (rn_e_1 = INT64_C(256)), rn_e_0 != rn_e_1))) {
rn_fn_2(INT64_C(2));
return;
}
int64_t rn_v_89 = rn_fn_14("_");
if ((_Bool)((!rn_v_89))) {
int64_t rn_v_90 = rn_v_0.r_field_2;
int64_t rn_v_91 = rn_v_0.r_field_1;
int64_t rn_v_92 = ((rn_e_2 = rn_v_90), (rn_e_3 = rn_v_91), rn_fn_27(rn_e_2, rn_e_3));
int64_t rn_v_93 = rn_fn_14("true");
int64_t rn_v_94 = rn_fn_14("false");
if ((_Bool)(((((rn_e_4 = rn_v_92), (rn_e_5 = INT64_C(0)), rn_e_4 >= rn_e_5) || rn_v_93) || rn_v_94))) {
rn_fn_2(INT64_C(6));
return;
}
int64_t rn_v_95 = ((rn_e_6 = rn_v_90), (rn_e_7 = rn_v_91), (rn_e_8 = rn_v_88), (rn_e_9 = 0), (rn_e_10 = 0), rn_fn_28(rn_e_6, rn_e_7, rn_e_8, rn_e_9, rn_e_10));
if ((_Bool)(((rn_e_11 = rn_v_17), (rn_e_12 = INT64_C(0)), rn_e_11 != rn_e_12))) {
return;
}
int64_t rn_v_96 = ((rn_e_13 = rn_v_95), (rn_e_14 = INT64_C(3)), rn_i64_mul(rn_e_13, rn_e_14));
rn_array_set(rn_v_64, rn_v_96, ((rn_e_15 = rn_v_85), (rn_e_16 = INT64_C(1)), rn_i64_add(rn_e_15, rn_e_16)));
rn_array_set(rn_v_64, ((rn_e_17 = rn_v_96), (rn_e_18 = INT64_C(1)), rn_i64_add(rn_e_17, rn_e_18)), rn_v_86);
rn_array_set(rn_v_64, ((rn_e_19 = rn_v_96), (rn_e_20 = INT64_C(2)), rn_i64_add(rn_e_19, rn_e_20)), rn_v_87);
}
rn_fn_12();
}
static void rn_fn_80(int64_t rn_v_85, int64_t rn_v_86, int64_t rn_v_87, int64_t rn_v_88) {
int64_t rn_e_0;
int64_t rn_e_1;
int64_t rn_e_2;
int64_t rn_e_3;
int64_t rn_e_4;
int64_t rn_e_5;
int64_t rn_e_6;
int64_t rn_e_7;
int64_t rn_e_8;
int64_t rn_e_9;
int64_t rn_e_10;
int64_t rn_e_11;
int64_t rn_e_12;
int64_t rn_e_13;
int64_t rn_e_14;
int64_t rn_e_15;
int64_t rn_e_16;
int64_t rn_e_17;
int64_t rn_e_18;
int64_t rn_e_19;
int64_t rn_e_20;
int64_t rn_e_21;
int64_t rn_e_22;
int64_t rn_e_23;
int64_t rn_e_24;
int64_t rn_e_25;
int64_t rn_e_26;
int64_t rn_e_27;
int64_t rn_e_28;
int64_t rn_e_29;
int64_t rn_e_30;
int64_t rn_e_31;
int64_t rn_e_32;
int64_t rn_e_33;
int64_t rn_e_34;
int64_t rn_e_35;
int64_t rn_e_36;
int64_t rn_e_37;
int64_t rn_e_38;
int64_t rn_e_39;
int64_t rn_e_40;
int64_t rn_e_41;
int64_t rn_e_42;
int64_t rn_e_43;
int64_t rn_e_44;
int64_t rn_e_45;
int64_t rn_v_89 = ((rn_e_0 = rn_v_0.r_field_2), (rn_e_1 = rn_v_0.r_field_1), rn_fn_52(rn_e_0, rn_e_1));
if ((_Bool)(((rn_e_2 = rn_v_89), (rn_e_3 = INT64_C(0)), rn_e_2 == rn_e_3))) {
rn_fn_2(INT64_C(6));
return;
}
((rn_e_4 = rn_v_86), (rn_e_5 = rn_v_89), (rn_e_6 = rn_v_88), rn_fn_40(rn_e_4, rn_e_5, rn_e_6));
rn_fn_12();
rn_fn_16(INT64_C(266));
int64_t rn_v_90 = rn_fn_55(rn_v_89);
if ((_Bool)(((rn_e_7 = rn_v_17), (rn_e_8 = INT64_C(0)), rn_e_7 != rn_e_8))) {
return;
}
int64_t rn_v_91 = ((rn_e_11 = (((rn_e_9 = rn_v_86), (rn_e_10 = INT64_C(1024)), rn_i64_sub(rn_e_9, rn_e_10)))), (rn_e_12 = INT64_C(6)), rn_i64_mul(rn_e_11, rn_e_12));
int64_t rn_v_92 = ((rn_e_17 = (((rn_e_15 = rn_array_get(rn_v_60, ((rn_e_13 = rn_v_91), (rn_e_14 = INT64_C(2)), rn_i64_add(rn_e_13, rn_e_14)))), (rn_e_16 = rn_v_90), rn_i64_add(rn_e_15, rn_e_16)))), (rn_e_18 = INT64_C(4)), rn_i64_mul(rn_e_17, rn_e_18));
int64_t rn_v_93 = rn_array_get(rn_v_61, ((rn_e_19 = rn_v_92), (rn_e_20 = INT64_C(2)), rn_i64_add(rn_e_19, rn_e_20)));
int64_t rn_v_94 = rn_array_get(rn_v_61, ((rn_e_21 = rn_v_92), (rn_e_22 = INT64_C(3)), rn_i64_add(rn_e_21, rn_e_22)));
int64_t rn_v_95 = rn_fn_15(INT64_C(40));
int64_t rn_v_96 = INT64_C(0);
if ((_Bool)(rn_v_95)) {
if ((_Bool)(((rn_e_23 = rn_v_0.r_field_3), (rn_e_24 = INT64_C(41)), rn_e_23 != rn_e_24))) {
while ((_Bool)(((rn_e_25 = rn_v_17), (rn_e_26 = INT64_C(0)), rn_e_25 == rn_e_26))) {
if ((_Bool)(((rn_e_27 = rn_v_96), (rn_e_28 = rn_v_94), rn_e_27 >= rn_e_28))) {
rn_fn_2(INT64_C(9));
break;
}
((rn_e_29 = rn_v_85), (rn_e_30 = rn_v_90), (rn_e_31 = rn_v_96), (rn_e_32 = rn_array_get(rn_v_62, ((rn_e_33 = rn_v_93), (rn_e_34 = rn_v_96), rn_i64_add(rn_e_33, rn_e_34)))), rn_fn_79(rn_e_29, rn_e_30, rn_e_31, rn_e_32));
rn_v_96 = ((rn_e_35 = rn_v_96), (rn_e_36 = INT64_C(1)), rn_i64_add(rn_e_35, rn_e_36));
int64_t rn_v_97 = rn_fn_15(INT64_C(44));
if ((_Bool)((!rn_v_97))) {
break;
}
}
}
if ((_Bool)(((rn_e_37 = rn_v_96), (rn_e_38 = rn_v_94), rn_e_37 != rn_e_38))) {
rn_fn_2(INT64_C(9));
}
rn_fn_16(INT64_C(41));
}
else if ((_Bool)(((rn_e_39 = rn_v_94), (rn_e_40 = INT64_C(0)), rn_e_39 != rn_e_40))) {
rn_fn_2(INT64_C(9));
}
((rn_e_41 = rn_v_87), (rn_e_42 = rn_v_86), (rn_e_43 = rn_v_90), (rn_e_44 = INT64_C(0)), (rn_e_45 = rn_v_88), rn_fn_78(rn_e_41, rn_e_42, rn_e_43, rn_e_44, rn_e_45));
rn_fn_77(rn_v_85);
int64_t rn_v_97 = rn_fn_54(rn_v_86);
if ((_Bool)(rn_v_97)) {
rn_fn_17(".tag");
}
rn_fn_17(" == ");
rn_fn_29(rn_v_90);
}
static void rn_fn_81(int64_t rn_v_85, int64_t rn_v_86, int64_t rn_v_87) {
int64_t rn_e_0;
int64_t rn_e_1;
int64_t rn_e_2;
int64_t rn_e_3;
int64_t rn_e_4;
int64_t rn_e_5;
int64_t rn_e_6;
int64_t rn_e_7;
int64_t rn_e_8;
int64_t rn_e_9;
int64_t rn_e_10;
int64_t rn_e_11;
int64_t rn_e_12;
int64_t rn_e_13;
int64_t rn_e_14;
int64_t rn_e_15;
int64_t rn_e_16;
int64_t rn_e_17;
int64_t rn_e_18;
int64_t rn_e_19;
int64_t rn_e_20;
int64_t rn_e_21;
int64_t rn_e_22;
int64_t rn_e_23;
int64_t rn_e_24;
int64_t rn_e_25;
int64_t rn_e_26;
int64_t rn_e_27;
int64_t rn_e_28;
int64_t rn_e_29;
int64_t rn_e_30;
int64_t rn_e_31;
int64_t rn_e_32;
int64_t rn_e_33;
int64_t rn_e_34;
int64_t rn_e_35;
int64_t rn_e_36;
int64_t rn_e_37;
int64_t rn_e_38;
int64_t rn_e_39;
int64_t rn_e_40;
int64_t rn_e_41;
int64_t rn_e_42;
int64_t rn_e_43;
int64_t rn_e_44;
int64_t rn_e_45;
int64_t rn_v_88 = rn_v_0.r_field_2;
int64_t rn_v_89 = rn_fn_14("true");
int64_t rn_v_90 = rn_fn_14("false");
int64_t rn_v_91 = rn_fn_15(INT64_C(45));
if ((_Bool)((rn_v_91 || ((rn_e_0 = rn_v_0.r_field_3), (rn_e_1 = INT64_C(257)), rn_e_0 == rn_e_1)))) {
((rn_e_2 = INT64_C(1)), (rn_e_3 = rn_v_86), (rn_e_4 = rn_v_88), rn_fn_40(rn_e_2, rn_e_3, rn_e_4));
if ((_Bool)(((rn_e_5 = rn_v_0.r_field_3), (rn_e_6 = INT64_C(257)), rn_e_5 != rn_e_6))) {
rn_fn_2(INT64_C(2));
return;
}
int64_t rn_v_92 = INT64_C(0);
int64_t rn_v_93 = INT64_C(0);
rn_v_93 = rn_v_0.r_field_2;
while ((_Bool)(((rn_e_7 = rn_v_93), (rn_e_8 = rn_v_0.r_field_1), rn_e_7 < rn_e_8))) {
rn_v_92 = ((rn_e_11 = ((rn_e_9 = rn_v_92), (rn_e_10 = INT64_C(10)), rn_i64_mul(rn_e_9, rn_e_10))), (rn_e_12 = (((rn_e_13 = rn_array_get(rn_v_1, rn_v_93)), (rn_e_14 = INT64_C(48)), rn_i64_sub(rn_e_13, rn_e_14)))), rn_i64_add(rn_e_11, rn_e_12));
rn_v_93 = ((rn_e_15 = rn_v_93), (rn_e_16 = INT64_C(1)), rn_i64_add(rn_e_15, rn_e_16));
}
if ((_Bool)(rn_v_91)) {
rn_v_92 = rn_i64_neg(rn_v_92);
}
((rn_e_17 = rn_v_87), (rn_e_18 = rn_v_86), (rn_e_19 = rn_v_92), (rn_e_20 = INT64_C(0)), (rn_e_21 = rn_v_88), rn_fn_78(rn_e_17, rn_e_18, rn_e_19, rn_e_20, rn_e_21));
rn_fn_77(rn_v_85);
rn_fn_17(" == ");
if ((_Bool)(rn_v_91)) {
rn_fn_17("-");
}
rn_fn_17("INT64_C(");
rn_fn_18();
rn_fn_12();
rn_fn_17(")");
}
else if ((_Bool)(((rn_e_22 = rn_v_0.r_field_3), (rn_e_23 = INT64_C(258)), rn_e_22 == rn_e_23))) {
((rn_e_24 = INT64_C(3)), (rn_e_25 = rn_v_86), (rn_e_26 = rn_v_88), rn_fn_40(rn_e_24, rn_e_25, rn_e_26));
((rn_e_27 = rn_v_87), (rn_e_28 = rn_v_86), (rn_e_29 = rn_v_0.r_field_2), (rn_e_30 = rn_v_0.r_field_1), (rn_e_31 = rn_v_88), rn_fn_78(rn_e_27, rn_e_28, rn_e_29, rn_e_30, rn_e_31));
rn_fn_17("strcmp(");
rn_fn_77(rn_v_85);
rn_fn_17(", ");
rn_fn_22();
rn_fn_12();
rn_fn_17(") == 0");
}
else if ((_Bool)((rn_v_89 || rn_v_90))) {
((rn_e_32 = INT64_C(2)), (rn_e_33 = rn_v_86), (rn_e_34 = rn_v_88), rn_fn_40(rn_e_32, rn_e_33, rn_e_34));
int64_t rn_v_92 = INT64_C(0);
if ((_Bool)(rn_v_89)) {
rn_v_92 = INT64_C(1);
}
((rn_e_35 = rn_v_87), (rn_e_36 = rn_v_86), (rn_e_37 = rn_v_92), (rn_e_38 = INT64_C(0)), (rn_e_39 = rn_v_88), rn_fn_78(rn_e_35, rn_e_36, rn_e_37, rn_e_38, rn_e_39));
rn_fn_77(rn_v_85);
rn_fn_17(" == ");
rn_fn_29(rn_v_92);
rn_fn_12();
}
else if ((_Bool)(((rn_e_40 = rn_v_0.r_field_3), (rn_e_41 = INT64_C(256)), rn_e_40 == rn_e_41))) {
((rn_e_42 = rn_v_85), (rn_e_43 = rn_v_86), (rn_e_44 = rn_v_87), (rn_e_45 = rn_v_88), rn_fn_80(rn_e_42, rn_e_43, rn_e_44, rn_e_45));
}
else {
rn_fn_2(INT64_C(2));
}
}
static int64_t rn_fn_82(int64_t rn_v_85) {
int64_t rn_e_0;
int64_t rn_e_1;
int64_t rn_e_2;
int64_t rn_e_3;
rn_fn_12();
int64_t rn_v_86 = rn_fn_15(INT64_C(40));
int64_t rn_v_87 = rn_v_75;
rn_v_75 = rn_v_86;
int64_t rn_v_88 = rn_v_0.r_field_2;
int64_t rn_v_89 = ((rn_e_0 = INT64_C(1)), (rn_e_1 = rn_v_85), rn_fn_94(rn_e_0, rn_e_1));
rn_v_75 = rn_v_87;
if ((_Bool)(rn_v_86)) {
rn_fn_16(INT64_C(41));
}
int64_t rn_v_90 = rn_fn_76(rn_v_89);
if ((_Bool)((!rn_v_90))) {
((rn_e_2 = INT64_C(7)), (rn_e_3 = rn_v_88), rn_fn_1(rn_e_2, rn_e_3));
}
rn_fn_16(INT64_C(123));
return rn_v_89;
rn_missing_return("bootstrap function");
return 0;
}
static int64_t rn_fn_83(int64_t rn_v_85, int64_t rn_v_86, int64_t rn_v_87, int64_t rn_v_88) {
int64_t rn_e_0;
int64_t rn_e_1;
int64_t rn_e_2;
int64_t rn_e_3;
int64_t rn_e_4;
int64_t rn_e_5;
int64_t rn_e_6;
int64_t rn_e_7;
int64_t rn_e_8;
int64_t rn_e_9;
int64_t rn_e_10;
int64_t rn_e_11;
int64_t rn_e_12;
int64_t rn_e_13;
int64_t rn_e_14;
int64_t rn_e_15;
int64_t rn_e_16;
int64_t rn_e_17;
int64_t rn_e_18;
int64_t rn_e_19;
int64_t rn_e_20;
int64_t rn_e_21;
int64_t rn_e_22;
int64_t rn_e_23;
int64_t rn_e_24;
int64_t rn_e_25;
int64_t rn_e_26;
int64_t rn_e_27;
int64_t rn_e_28;
int64_t rn_e_29;
int64_t rn_e_30;
int64_t rn_e_31;
int64_t rn_e_32;
int64_t rn_e_33;
int64_t rn_e_34;
int64_t rn_e_35;
int64_t rn_e_36;
int64_t rn_e_37;
int64_t rn_e_38;
int64_t rn_e_39;
int64_t rn_e_40;
int64_t rn_e_41;
int64_t rn_e_42;
int64_t rn_e_43;
int64_t rn_e_44;
int64_t rn_e_45;
int64_t rn_e_46;
int64_t rn_e_47;
int64_t rn_e_48;
int64_t rn_e_49;
int64_t rn_e_50;
int64_t rn_e_51;
int64_t rn_e_52;
int64_t rn_e_53;
int64_t rn_e_54;
int64_t rn_e_55;
int64_t rn_e_56;
int64_t rn_e_57;
int64_t rn_e_58;
int64_t rn_e_59;
int64_t rn_e_60;
int64_t rn_e_61;
int64_t rn_e_62;
int64_t rn_e_63;
int64_t rn_e_64;
int64_t rn_e_65;
int64_t rn_e_66;
int64_t rn_e_67;
int64_t rn_e_68;
int64_t rn_e_69;
int64_t rn_v_89 = rn_v_71;
int64_t rn_v_90 = INT64_C(0);
int64_t rn_v_91 = 0;
int64_t rn_v_92 = INT64_C(0);
while ((_Bool)((((rn_e_0 = rn_v_17), (rn_e_1 = INT64_C(0)), rn_e_0 == rn_e_1) && ((rn_e_2 = rn_v_0.r_field_3), (rn_e_3 = INT64_C(125)), rn_e_2 != rn_e_3)))) {
int64_t rn_v_93 = rn_v_25;
int64_t rn_v_94 = rn_v_44;
rn_v_44 = rn_v_93;
if ((_Bool)(rn_v_87)) {
rn_fn_17("((");
}
else if ((_Bool)(((rn_e_4 = rn_v_90), (rn_e_5 = INT64_C(0)), rn_e_4 == rn_e_5))) {
rn_fn_17("if (");
}
else {
rn_fn_17("else if (");
}
int64_t rn_v_95 = rn_fn_14("_");
if ((_Bool)(rn_v_95)) {
rn_v_91 = 1;
rn_fn_12();
rn_fn_17("1");
if ((_Bool)(((rn_e_6 = rn_v_0.r_field_3), (rn_e_7 = INT64_C(268)), rn_e_6 == rn_e_7))) {
rn_fn_2(INT64_C(9));
}
}
else {
int64_t rn_v_96 = INT64_C(0);
while ((_Bool)(((rn_e_8 = rn_v_17), (rn_e_9 = INT64_C(0)), rn_e_8 == rn_e_9))) {
int64_t rn_v_97 = rn_v_0.r_field_2;
int64_t rn_v_98 = rn_fn_14("_");
if ((_Bool)(rn_v_98)) {
rn_fn_2(INT64_C(9));
break;
}
((rn_e_10 = rn_v_85), (rn_e_11 = rn_v_86), (rn_e_12 = rn_v_89), rn_fn_81(rn_e_10, rn_e_11, rn_e_12));
int64_t rn_v_99 = rn_fn_15(INT64_C(268));
if ((_Bool)((((rn_e_13 = rn_v_25), (rn_e_14 = rn_v_93), rn_e_13 != rn_e_14) && ((rn_v_99 || ((rn_e_15 = rn_v_96), (rn_e_16 = INT64_C(0)), rn_e_15 != rn_e_16)))))) {
((rn_e_17 = INT64_C(9)), (rn_e_18 = rn_v_97), rn_fn_1(rn_e_17, rn_e_18));
}
if ((_Bool)((!rn_v_99))) {
break;
}
rn_v_96 = ((rn_e_19 = rn_v_96), (rn_e_20 = INT64_C(1)), rn_i64_add(rn_e_19, rn_e_20));
rn_fn_17(" || ");
}
}
rn_fn_16(INT64_C(267));
int64_t rn_v_96 = rn_v_0.r_field_2;
if ((_Bool)(rn_v_87)) {
rn_fn_17(") \077 ");
int64_t rn_v_97 = ((rn_e_21 = INT64_C(1)), (rn_e_22 = rn_v_88), rn_fn_94(rn_e_21, rn_e_22));
int64_t rn_v_98 = rn_fn_76(rn_v_97);
if ((_Bool)(((((!rn_v_98) && ((rn_e_23 = rn_v_97), (rn_e_24 = INT64_C(6)), rn_e_23 != rn_e_24))) || ((rn_e_25 = rn_array_get(rn_v_67, rn_v_97)), (rn_e_26 = INT64_C(0)), rn_e_25 != rn_e_26)))) {
((rn_e_27 = INT64_C(7)), (rn_e_28 = rn_v_96), rn_fn_1(rn_e_27, rn_e_28));
}
if ((_Bool)(((rn_e_29 = rn_v_90), (rn_e_30 = INT64_C(0)), rn_e_29 == rn_e_30))) {
rn_v_92 = rn_v_97;
}
else {
((rn_e_31 = rn_v_92), (rn_e_32 = rn_v_97), (rn_e_33 = rn_v_96), rn_fn_40(rn_e_31, rn_e_32, rn_e_33));
}
rn_fn_17(" : ");
}
else {
rn_fn_17(") ");
if ((_Bool)(((rn_e_34 = rn_v_0.r_field_3), (rn_e_35 = INT64_C(123)), rn_e_34 == rn_e_35))) {
rn_fn_109(rn_v_88);
}
else {
rn_fn_100(rn_v_88);
}
}
rn_v_25 = rn_v_93;
rn_v_44 = rn_v_94;
rn_v_90 = ((rn_e_36 = rn_v_90), (rn_e_37 = INT64_C(1)), rn_i64_add(rn_e_36, rn_e_37));
int64_t rn_v_97 = rn_fn_15(INT64_C(44));
if ((_Bool)((rn_v_87 && (!rn_v_97)))) {
break;
}
}
int64_t rn_v_93 = ((rn_e_38 = rn_v_71), (rn_e_39 = rn_v_89), rn_i64_sub(rn_e_38, rn_e_39));
rn_v_71 = rn_v_89;
if ((_Bool)(((rn_e_40 = rn_v_90), (rn_e_41 = INT64_C(0)), rn_e_40 == rn_e_41))) {
rn_fn_2(INT64_C(9));
}
if ((_Bool)((!rn_v_91))) {
if ((_Bool)((((rn_e_42 = rn_v_86), (rn_e_43 = INT64_C(1024)), rn_e_42 > rn_e_43) && ((rn_e_44 = rn_v_93), (rn_e_45 = rn_array_get(rn_v_60, ((rn_e_50 = ((rn_e_48 = (((rn_e_46 = rn_v_86), (rn_e_47 = INT64_C(1024)), rn_i64_sub(rn_e_46, rn_e_47)))), (rn_e_49 = INT64_C(6)), rn_i64_mul(rn_e_48, rn_e_49))), (rn_e_51 = INT64_C(3)), rn_i64_add(rn_e_50, rn_e_51)))), rn_e_44 != rn_e_45)))) {
rn_fn_2(INT64_C(9));
}
if ((_Bool)((rn_v_87 && (((((rn_e_52 = rn_v_86), (rn_e_53 = INT64_C(1)), rn_e_52 == rn_e_53) || ((rn_e_54 = rn_v_86), (rn_e_55 = INT64_C(3)), rn_e_54 == rn_e_55)) || ((((rn_e_56 = rn_v_86), (rn_e_57 = INT64_C(2)), rn_e_56 == rn_e_57) && ((rn_e_58 = rn_v_93), (rn_e_59 = INT64_C(2)), rn_e_58 != rn_e_59)))))))) {
rn_fn_2(INT64_C(9));
}
}
rn_fn_16(INT64_C(125));
if ((_Bool)(rn_v_87)) {
if ((_Bool)(((rn_e_60 = rn_v_92), (rn_e_61 = INT64_C(3)), rn_e_60 == rn_e_61))) {
rn_fn_17("((const char *)0)");
}
else if ((_Bool)(((rn_e_62 = rn_v_92), (rn_e_63 = INT64_C(6)), rn_e_62 == rn_e_63))) {
rn_fn_17("0.0");
}
else if ((_Bool)(rn_fn_54(rn_v_92))) {
rn_fn_57(rn_v_92);
}
else {
rn_fn_17("INT64_C(0)");
}
while ((_Bool)((((rn_e_64 = rn_v_90), (rn_e_65 = INT64_C(0)), rn_e_64 > rn_e_65) && ((rn_e_66 = rn_v_17), (rn_e_67 = INT64_C(0)), rn_e_66 == rn_e_67)))) {
rn_fn_17(")");
rn_v_90 = ((rn_e_68 = rn_v_90), (rn_e_69 = INT64_C(1)), rn_i64_sub(rn_e_68, rn_e_69));
}
}
return rn_v_92;
rn_missing_return("bootstrap function");
return 0;
}
static void rn_fn_84(int64_t rn_v_85) {
rn_fn_17("rn_match_value_");
rn_fn_29(rn_v_85);
}
static void rn_fn_85(int64_t rn_v_85, int64_t rn_v_86) {
rn_fn_62(rn_v_86);
rn_fn_17("(&");
rn_fn_77(rn_v_85);
rn_fn_17(", 0)");
}
static int64_t rn_fn_86(int64_t rn_v_85, int64_t rn_v_86) {
int64_t rn_e_0;
int64_t rn_e_1;
int64_t rn_e_2;
int64_t rn_e_3;
int64_t rn_e_4;
int64_t rn_e_5;
int64_t rn_e_6;
int64_t rn_e_7;
int64_t rn_e_8;
int64_t rn_e_9;
int64_t rn_e_10;
int64_t rn_e_11;
int64_t rn_e_12;
int64_t rn_e_13;
int64_t rn_e_14;
int64_t rn_e_15;
int64_t rn_e_16;
int64_t rn_e_17;
if ((_Bool)((((rn_e_0 = rn_v_86), (rn_e_1 = INT64_C(64)), rn_e_0 > rn_e_1) || ((rn_e_2 = rn_v_72), (rn_e_3 = INT64_C(1024)), rn_e_2 >= rn_e_3)))) {
rn_fn_2(INT64_C(3));
return INT64_C(0);
}
int64_t rn_v_87 = rn_v_72;
rn_v_72 = ((rn_e_4 = rn_v_72), (rn_e_5 = INT64_C(1)), rn_i64_add(rn_e_4, rn_e_5));
if ((_Bool)(rn_v_85)) {
rn_fn_17("((");
}
else {
rn_fn_17("{\n");
}
int64_t rn_v_88 = rn_v_16;
int64_t rn_v_89 = rn_fn_82(rn_v_86);
rn_array_set(rn_v_65, rn_v_87, rn_v_89);
rn_array_set(rn_v_66, rn_v_87, INT64_C(0));
int64_t rn_v_90 = ((rn_e_6 = rn_array_get(rn_v_67, rn_v_89)), (rn_e_7 = INT64_C(0)), rn_e_6 != rn_e_7);
int64_t rn_v_91 = rn_v_16;
rn_fn_77(rn_v_87);
rn_fn_17(" = ");
if ((_Bool)(rn_v_90)) {
rn_fn_63(rn_v_89);
rn_fn_17("(");
}
((rn_e_8 = rn_v_88), (rn_e_9 = rn_v_91), rn_fn_88(rn_e_8, rn_e_9));
if ((_Bool)(rn_v_90)) {
rn_fn_17(")");
}
if ((_Bool)(rn_v_85)) {
rn_fn_17("), ");
}
else {
rn_fn_17(";\n");
}
int64_t rn_v_92 = rn_v_82;
int64_t rn_v_93 = rn_v_81;
if ((_Bool)((rn_v_90 && (!rn_v_85)))) {
int64_t rn_v_94 = rn_v_16;
((rn_e_10 = rn_v_87), (rn_e_11 = rn_v_89), rn_fn_85(rn_e_10, rn_e_11));
rn_fn_17(";\n");
rn_fn_102(rn_v_94);
}
if ((_Bool)((rn_v_90 && rn_v_85))) {
rn_fn_17("(");
rn_fn_84(rn_v_87);
rn_fn_17(" = ");
}
int64_t rn_v_94 = ((rn_e_12 = rn_v_87), (rn_e_13 = rn_v_89), (rn_e_14 = rn_v_85), (rn_e_15 = rn_v_86), rn_fn_83(rn_e_12, rn_e_13, rn_e_14, rn_e_15));
if ((_Bool)((rn_v_90 && rn_v_85))) {
rn_array_set(rn_v_66, rn_v_87, rn_v_94);
rn_fn_17("), ");
((rn_e_16 = rn_v_87), (rn_e_17 = rn_v_89), rn_fn_85(rn_e_16, rn_e_17));
rn_fn_17(", ");
rn_fn_84(rn_v_87);
}
if ((_Bool)(rn_v_85)) {
rn_fn_17(")");
}
else {
rn_fn_99(rn_v_92);
rn_v_82 = rn_v_92;
rn_v_81 = rn_v_93;
rn_fn_17("}\n");
}
return rn_v_94;
rn_missing_return("bootstrap function");
return 0;
}
static void rn_fn_87(int64_t rn_v_85, int64_t rn_v_86) {
int64_t rn_e_0;
int64_t rn_e_1;
int64_t rn_e_2;
int64_t rn_e_3;
int64_t rn_e_4;
int64_t rn_e_5;
int64_t rn_e_6;
int64_t rn_e_7;
int64_t rn_v_87 = INT64_C(0);
int64_t rn_v_88 = INT64_C(0);
rn_v_87 = rn_v_85;
rn_v_88 = ((rn_e_0 = rn_v_86), (rn_e_1 = INT64_C(1)), rn_i64_sub(rn_e_0, rn_e_1));
while ((_Bool)(((rn_e_2 = rn_v_87), (rn_e_3 = rn_v_88), rn_e_2 < rn_e_3))) {
int64_t rn_v_89 = rn_array_get(rn_v_14, rn_v_87);
rn_array_set(rn_v_14, rn_v_87, rn_array_get(rn_v_14, rn_v_88));
rn_array_set(rn_v_14, rn_v_88, rn_v_89);
rn_v_87 = ((rn_e_4 = rn_v_87), (rn_e_5 = INT64_C(1)), rn_i64_add(rn_e_4, rn_e_5));
rn_v_88 = ((rn_e_6 = rn_v_88), (rn_e_7 = INT64_C(1)), rn_i64_sub(rn_e_6, rn_e_7));
}
}
static void rn_fn_88(int64_t rn_v_85, int64_t rn_v_86) {
int64_t rn_e_0;
int64_t rn_e_1;
int64_t rn_e_2;
int64_t rn_e_3;
int64_t rn_e_4;
int64_t rn_e_5;
int64_t rn_e_6;
int64_t rn_e_7;
if ((_Bool)(((rn_e_0 = rn_v_17), (rn_e_1 = INT64_C(0)), rn_e_0 != rn_e_1))) {
return;
}
((rn_e_2 = rn_v_85), (rn_e_3 = rn_v_86), rn_fn_87(rn_e_2, rn_e_3));
((rn_e_4 = rn_v_86), (rn_e_5 = rn_v_16), rn_fn_87(rn_e_4, rn_e_5));
((rn_e_6 = rn_v_85), (rn_e_7 = rn_v_16), rn_fn_87(rn_e_6, rn_e_7));
}
static void rn_fn_89(int64_t rn_v_85) {
int64_t rn_e_0;
int64_t rn_e_1;
int64_t rn_e_2;
int64_t rn_e_3;
int64_t rn_e_4;
int64_t rn_e_5;
int64_t rn_e_6;
int64_t rn_e_7;
int64_t rn_e_8;
int64_t rn_e_9;
int64_t rn_e_10;
int64_t rn_e_11;
int64_t rn_e_12;
int64_t rn_e_13;
int64_t rn_e_14;
int64_t rn_e_15;
int64_t rn_e_16;
int64_t rn_e_17;
if ((_Bool)((((rn_e_0 = rn_v_72), (rn_e_1 = INT64_C(0)), rn_e_0 == rn_e_1) || ((rn_e_2 = rn_v_17), (rn_e_3 = INT64_C(0)), rn_e_2 != rn_e_3)))) {
return;
}
int64_t rn_v_86 = rn_v_16;
int64_t rn_v_87 = INT64_C(0);
while ((_Bool)((((rn_e_4 = rn_v_87), (rn_e_5 = rn_v_72), rn_e_4 < rn_e_5) && ((rn_e_6 = rn_v_17), (rn_e_7 = INT64_C(0)), rn_e_6 == rn_e_7)))) {
((rn_e_8 = rn_v_16), (rn_e_9 = rn_array_get(rn_v_65, rn_v_87)), rn_fn_74(rn_e_8, rn_e_9));
rn_fn_77(rn_v_87);
rn_fn_17(";\n");
if ((_Bool)(((rn_e_10 = rn_array_get(rn_v_66, rn_v_87)), (rn_e_11 = INT64_C(0)), rn_e_10 != rn_e_11))) {
((rn_e_12 = rn_v_16), (rn_e_13 = rn_array_get(rn_v_66, rn_v_87)), rn_fn_74(rn_e_12, rn_e_13));
rn_fn_84(rn_v_87);
rn_fn_17(";\n");
}
rn_v_87 = ((rn_e_14 = rn_v_87), (rn_e_15 = INT64_C(1)), rn_i64_add(rn_e_14, rn_e_15));
}
((rn_e_16 = rn_v_85), (rn_e_17 = rn_v_86), rn_fn_88(rn_e_16, rn_e_17));
}
static void rn_fn_90(int64_t rn_v_85) {
rn_fn_17("rn_arr_tmp_");
rn_fn_29(rn_v_85);
}
static int64_t rn_fn_91(int64_t rn_v_85) {
int64_t rn_e_0;
int64_t rn_e_1;
int64_t rn_e_2;
int64_t rn_e_3;
int64_t rn_e_4;
int64_t rn_e_5;
int64_t rn_e_6;
int64_t rn_e_7;
int64_t rn_e_8;
int64_t rn_e_9;
int64_t rn_e_10;
int64_t rn_e_11;
int64_t rn_e_12;
int64_t rn_e_13;
int64_t rn_e_14;
int64_t rn_e_15;
int64_t rn_e_16;
int64_t rn_e_17;
int64_t rn_e_18;
int64_t rn_e_19;
int64_t rn_e_20;
int64_t rn_e_21;
int64_t rn_e_22;
int64_t rn_e_23;
int64_t rn_e_24;
int64_t rn_e_25;
int64_t rn_e_26;
int64_t rn_e_27;
int64_t rn_e_28;
int64_t rn_e_29;
int64_t rn_e_30;
int64_t rn_e_31;
int64_t rn_e_32;
if ((_Bool)(rn_v_39)) {
rn_fn_2(INT64_C(14));
return INT64_C(0);
}
if ((_Bool)((!rn_v_76))) {
rn_fn_2(INT64_C(8));
return INT64_C(0);
}
if ((_Bool)(((rn_e_0 = rn_v_77), (rn_e_1 = INT64_C(4096)), rn_e_0 >= rn_e_1))) {
rn_fn_2(INT64_C(3));
return INT64_C(0);
}
int64_t rn_v_86 = rn_v_77;
rn_v_77 = ((rn_e_2 = rn_v_77), (rn_e_3 = INT64_C(1)), rn_i64_add(rn_e_2, rn_e_3));
rn_fn_12();
rn_fn_17("(");
rn_fn_90(rn_v_86);
rn_fn_17(" = rn_array_literal(");
if ((_Bool)(((rn_e_4 = rn_v_0.r_field_3), (rn_e_5 = INT64_C(93)), rn_e_4 == rn_e_5))) {
rn_fn_12();
rn_fn_17("0, NULL))");
return INT64_C(4);
}
int64_t rn_v_87 = rn_v_16;
rn_fn_17(", (const int64_t[]){");
int64_t rn_v_88 = INT64_C(0);
while ((_Bool)((((rn_e_6 = rn_v_17), (rn_e_7 = INT64_C(0)), rn_e_6 == rn_e_7) && ((rn_e_8 = rn_v_0.r_field_3), (rn_e_9 = INT64_C(93)), rn_e_8 != rn_e_9)))) {
if ((_Bool)(((rn_e_10 = rn_v_88), (rn_e_11 = INT64_C(4096)), rn_e_10 >= rn_e_11))) {
rn_fn_2(INT64_C(3));
break;
}
if ((_Bool)(((rn_e_12 = rn_v_88), (rn_e_13 = INT64_C(0)), rn_e_12 != rn_e_13))) {
rn_fn_17(", ");
}
int64_t rn_v_89 = rn_v_0.r_field_2;
if ((_Bool)(((rn_e_14 = rn_v_34), (rn_e_15 = INT64_C(0)), rn_e_14 != rn_e_15))) {
rn_v_35 = ((rn_e_16 = rn_v_35), (rn_e_17 = INT64_C(1)), rn_i64_add(rn_e_16, rn_e_17));
}
int64_t rn_v_90 = ((rn_e_18 = INT64_C(1)), (rn_e_19 = ((rn_e_20 = rn_v_85), (rn_e_21 = INT64_C(1)), rn_i64_add(rn_e_20, rn_e_21))), rn_fn_94(rn_e_18, rn_e_19));
if ((_Bool)(((rn_e_22 = rn_v_34), (rn_e_23 = INT64_C(0)), rn_e_22 != rn_e_23))) {
rn_v_35 = ((rn_e_24 = rn_v_35), (rn_e_25 = INT64_C(1)), rn_i64_sub(rn_e_24, rn_e_25));
}
((rn_e_26 = INT64_C(1)), (rn_e_27 = rn_v_90), (rn_e_28 = rn_v_89), rn_fn_40(rn_e_26, rn_e_27, rn_e_28));
rn_v_88 = ((rn_e_29 = rn_v_88), (rn_e_30 = INT64_C(1)), rn_i64_add(rn_e_29, rn_e_30));
int64_t rn_v_91 = rn_fn_15(INT64_C(44));
if ((_Bool)((!rn_v_91))) {
break;
}
}
rn_fn_16(INT64_C(93));
rn_fn_17("}))");
int64_t rn_v_89 = rn_v_16;
rn_fn_29(rn_v_88);
((rn_e_31 = rn_v_87), (rn_e_32 = rn_v_89), rn_fn_88(rn_e_31, rn_e_32));
return INT64_C(4);
rn_missing_return("bootstrap function");
return 0;
}
static void rn_fn_92(int64_t rn_v_85, int64_t rn_v_86) {
int64_t rn_e_0;
int64_t rn_e_1;
int64_t rn_e_2;
int64_t rn_e_3;
int64_t rn_e_4;
int64_t rn_e_5;
int64_t rn_e_6;
int64_t rn_e_7;
int64_t rn_e_8;
int64_t rn_e_9;
int64_t rn_e_10;
int64_t rn_e_11;
int64_t rn_e_12;
int64_t rn_e_13;
int64_t rn_e_14;
int64_t rn_e_15;
int64_t rn_e_16;
int64_t rn_e_17;
if ((_Bool)((((rn_e_0 = rn_v_17), (rn_e_1 = INT64_C(0)), rn_e_0 != rn_e_1) || ((rn_e_2 = rn_v_77), (rn_e_3 = rn_v_86), rn_e_2 == rn_e_3)))) {
return;
}
int64_t rn_v_87 = rn_v_16;
int64_t rn_v_88 = INT64_C(0);
rn_v_88 = rn_v_86;
while ((_Bool)((((rn_e_4 = rn_v_88), (rn_e_5 = rn_v_77), rn_e_4 < rn_e_5) && ((rn_e_6 = rn_v_17), (rn_e_7 = INT64_C(0)), rn_e_6 == rn_e_7)))) {
rn_fn_17("rn_i64_array *");
rn_fn_90(rn_v_88);
rn_fn_17(" = NULL;\n");
rn_v_88 = ((rn_e_8 = rn_v_88), (rn_e_9 = INT64_C(1)), rn_i64_add(rn_e_8, rn_e_9));
}
((rn_e_10 = rn_v_85), (rn_e_11 = rn_v_87), rn_fn_88(rn_e_10, rn_e_11));
while ((_Bool)((((rn_e_12 = rn_v_88), (rn_e_13 = rn_v_86), rn_e_12 > rn_e_13) && ((rn_e_14 = rn_v_17), (rn_e_15 = INT64_C(0)), rn_e_14 == rn_e_15)))) {
rn_v_88 = ((rn_e_16 = rn_v_88), (rn_e_17 = INT64_C(1)), rn_i64_sub(rn_e_16, rn_e_17));
rn_fn_17("rn_array_release(");
rn_fn_90(rn_v_88);
rn_fn_17(");\n");
}
}
static void rn_fn_93(int64_t rn_v_85, int64_t rn_v_86, int64_t rn_v_87, int64_t rn_v_88, int64_t rn_v_89) {
int64_t rn_e_0;
int64_t rn_e_1;
int64_t rn_e_2;
int64_t rn_e_3;
int64_t rn_e_4;
int64_t rn_e_5;
int64_t rn_e_6;
int64_t rn_e_7;
int64_t rn_e_8;
int64_t rn_e_9;
int64_t rn_e_10;
int64_t rn_e_11;
int64_t rn_e_12;
int64_t rn_e_13;
int64_t rn_e_14;
int64_t rn_e_15;
int64_t rn_e_16;
int64_t rn_e_17;
int64_t rn_e_18;
int64_t rn_e_19;
int64_t rn_e_20;
int64_t rn_e_21;
const char *rn_e_22;
const char *rn_e_23;
int64_t rn_e_24;
int64_t rn_e_25;
int64_t rn_e_26;
int64_t rn_e_27;
int64_t rn_e_28;
int64_t rn_e_29;
int64_t rn_e_30;
int64_t rn_e_31;
int64_t rn_e_32;
int64_t rn_e_33;
const char *rn_v_90 = "";
if ((_Bool)((((rn_e_0 = rn_v_85), (rn_e_1 = INT64_C(6)), rn_e_0 == rn_e_1) && ((rn_e_2 = rn_v_86), (rn_e_3 = INT64_C(47)), rn_e_2 == rn_e_3)))) {
rn_v_90 = "rn_bootstrap_fdiv";
}
else if ((_Bool)((((rn_e_4 = rn_v_85), (rn_e_5 = INT64_C(1)), rn_e_4 == rn_e_5) && ((rn_e_6 = rn_v_86), (rn_e_7 = INT64_C(43)), rn_e_6 == rn_e_7)))) {
rn_v_90 = "rn_i64_add";
}
else if ((_Bool)((((rn_e_8 = rn_v_85), (rn_e_9 = INT64_C(1)), rn_e_8 == rn_e_9) && ((rn_e_10 = rn_v_86), (rn_e_11 = INT64_C(45)), rn_e_10 == rn_e_11)))) {
rn_v_90 = "rn_i64_sub";
}
else if ((_Bool)((((rn_e_12 = rn_v_85), (rn_e_13 = INT64_C(1)), rn_e_12 == rn_e_13) && ((rn_e_14 = rn_v_86), (rn_e_15 = INT64_C(42)), rn_e_14 == rn_e_15)))) {
rn_v_90 = "rn_i64_mul";
}
else if ((_Bool)((((rn_e_16 = rn_v_85), (rn_e_17 = INT64_C(1)), rn_e_16 == rn_e_17) && ((rn_e_18 = rn_v_86), (rn_e_19 = INT64_C(47)), rn_e_18 == rn_e_19)))) {
rn_v_90 = "rn_i64_div";
}
if ((_Bool)(((rn_e_20 = rn_v_85), (rn_e_21 = INT64_C(3)), rn_e_20 == rn_e_21))) {
rn_v_90 = "strcmp";
}
if ((_Bool)(((rn_e_22 = rn_v_90), (rn_e_23 = ""), strcmp(rn_e_22, rn_e_23) != 0))) {
rn_fn_17(rn_v_90);
rn_fn_17("(");
rn_fn_42(rn_v_89);
rn_fn_17(", ");
rn_fn_42(((rn_e_24 = rn_v_89), (rn_e_25 = INT64_C(1)), rn_i64_add(rn_e_24, rn_e_25)));
rn_fn_17(")");
if ((_Bool)(((rn_e_26 = rn_v_85), (rn_e_27 = INT64_C(3)), rn_e_26 == rn_e_27))) {
if ((_Bool)(((rn_e_28 = rn_v_86), (rn_e_29 = INT64_C(260)), rn_e_28 == rn_e_29))) {
rn_fn_17(" == 0");
}
else {
rn_fn_17(" != 0");
}
}
}
else {
rn_fn_42(rn_v_89);
rn_fn_17(" ");
((rn_e_30 = rn_v_87), (rn_e_31 = rn_v_88), rn_fn_19(rn_e_30, rn_e_31));
rn_fn_17(" ");
rn_fn_42(((rn_e_32 = rn_v_89), (rn_e_33 = INT64_C(1)), rn_i64_add(rn_e_32, rn_e_33)));
}
}
static int64_t rn_fn_94(int64_t rn_v_85, int64_t rn_v_86) {
int64_t rn_e_0;
int64_t rn_e_1;
int64_t rn_e_2;
int64_t rn_e_3;
int64_t rn_e_4;
int64_t rn_e_5;
int64_t rn_e_6;
int64_t rn_e_7;
int64_t rn_e_8;
int64_t rn_e_9;
int64_t rn_e_10;
int64_t rn_e_11;
int64_t rn_e_12;
int64_t rn_e_13;
int64_t rn_e_14;
int64_t rn_e_15;
int64_t rn_e_16;
int64_t rn_e_17;
int64_t rn_e_18;
int64_t rn_e_19;
int64_t rn_e_20;
int64_t rn_e_21;
int64_t rn_e_22;
int64_t rn_e_23;
int64_t rn_e_24;
int64_t rn_e_25;
int64_t rn_e_26;
const char *rn_e_27;
int64_t rn_e_28;
int64_t rn_e_29;
int64_t rn_e_30;
int64_t rn_e_31;
const char *rn_e_32;
int64_t rn_e_33;
int64_t rn_e_34;
int64_t rn_e_35;
int64_t rn_e_36;
const char *rn_e_37;
int64_t rn_e_38;
int64_t rn_e_39;
int64_t rn_e_40;
int64_t rn_e_41;
int64_t rn_e_42;
int64_t rn_e_43;
int64_t rn_e_44;
int64_t rn_e_45;
int64_t rn_e_46;
int64_t rn_e_47;
int64_t rn_e_48;
int64_t rn_e_49;
int64_t rn_e_50;
int64_t rn_e_51;
int64_t rn_e_52;
int64_t rn_e_53;
int64_t rn_e_54;
int64_t rn_e_55;
int64_t rn_e_56;
int64_t rn_e_57;
int64_t rn_e_58;
int64_t rn_e_59;
int64_t rn_e_60;
int64_t rn_e_61;
int64_t rn_e_62;
int64_t rn_e_63;
int64_t rn_e_64;
int64_t rn_e_65;
int64_t rn_e_66;
int64_t rn_e_67;
int64_t rn_e_68;
int64_t rn_e_69;
int64_t rn_e_70;
int64_t rn_e_71;
int64_t rn_e_72;
int64_t rn_e_73;
int64_t rn_e_74;
int64_t rn_e_75;
int64_t rn_e_76;
int64_t rn_e_77;
int64_t rn_e_78;
int64_t rn_e_79;
int64_t rn_e_80;
int64_t rn_e_81;
int64_t rn_e_82;
int64_t rn_e_83;
int64_t rn_e_84;
int64_t rn_e_85;
int64_t rn_e_86;
int64_t rn_e_87;
int64_t rn_e_88;
int64_t rn_e_89;
int64_t rn_e_90;
int64_t rn_e_91;
int64_t rn_e_92;
int64_t rn_e_93;
int64_t rn_e_94;
int64_t rn_e_95;
int64_t rn_e_96;
int64_t rn_e_97;
int64_t rn_e_98;
int64_t rn_e_99;
int64_t rn_e_100;
int64_t rn_e_101;
int64_t rn_e_102;
int64_t rn_e_103;
int64_t rn_e_104;
int64_t rn_e_105;
int64_t rn_e_106;
int64_t rn_e_107;
int64_t rn_e_108;
int64_t rn_e_109;
int64_t rn_e_110;
int64_t rn_e_111;
int64_t rn_e_112;
int64_t rn_e_113;
int64_t rn_e_114;
int64_t rn_e_115;
int64_t rn_e_116;
int64_t rn_e_117;
int64_t rn_e_118;
int64_t rn_e_119;
int64_t rn_e_120;
int64_t rn_e_121;
int64_t rn_e_122;
int64_t rn_e_123;
int64_t rn_e_124;
int64_t rn_e_125;
int64_t rn_e_126;
int64_t rn_e_127;
int64_t rn_e_128;
int64_t rn_e_129;
int64_t rn_e_130;
int64_t rn_e_131;
int64_t rn_e_132;
int64_t rn_e_133;
int64_t rn_e_134;
int64_t rn_e_135;
int64_t rn_e_136;
int64_t rn_e_137;
const char *rn_e_138;
int64_t rn_e_139;
int64_t rn_e_140;
int64_t rn_e_141;
int64_t rn_e_142;
const char *rn_e_143;
int64_t rn_e_144;
int64_t rn_e_145;
int64_t rn_e_146;
int64_t rn_e_147;
int64_t rn_e_148;
int64_t rn_e_149;
int64_t rn_e_150;
int64_t rn_e_151;
int64_t rn_e_152;
int64_t rn_e_153;
int64_t rn_e_154;
int64_t rn_e_155;
int64_t rn_e_156;
int64_t rn_e_157;
int64_t rn_e_158;
int64_t rn_e_159;
int64_t rn_e_160;
int64_t rn_e_161;
int64_t rn_e_162;
int64_t rn_e_163;
int64_t rn_e_164;
int64_t rn_e_165;
int64_t rn_e_166;
int64_t rn_e_167;
int64_t rn_e_168;
int64_t rn_e_169;
int64_t rn_e_170;
int64_t rn_e_171;
int64_t rn_e_172;
int64_t rn_e_173;
int64_t rn_e_174;
int64_t rn_e_175;
int64_t rn_e_176;
const char *rn_e_177;
int64_t rn_e_178;
int64_t rn_e_179;
int64_t rn_e_180;
int64_t rn_e_181;
int64_t rn_e_182;
int64_t rn_e_183;
int64_t rn_e_184;
int64_t rn_e_185;
int64_t rn_e_186;
int64_t rn_e_187;
int64_t rn_e_188;
int64_t rn_e_189;
int64_t rn_e_190;
int64_t rn_e_191;
int64_t rn_e_192;
int64_t rn_e_193;
int64_t rn_e_194;
int64_t rn_e_195;
int64_t rn_e_196;
int64_t rn_e_197;
int64_t rn_e_198;
int64_t rn_e_199;
int64_t rn_e_200;
int64_t rn_e_201;
int64_t rn_e_202;
int64_t rn_e_203;
int64_t rn_e_204;
int64_t rn_e_205;
int64_t rn_e_206;
int64_t rn_e_207;
int64_t rn_e_208;
int64_t rn_e_209;
int64_t rn_e_210;
int64_t rn_e_211;
int64_t rn_e_212;
int64_t rn_e_213;
int64_t rn_e_214;
int64_t rn_e_215;
int64_t rn_e_216;
if ((_Bool)(((rn_e_0 = rn_v_86), (rn_e_1 = INT64_C(64)), rn_e_0 > rn_e_1))) {
rn_fn_2(INT64_C(3));
return INT64_C(0);
}
int64_t rn_v_87 = rn_v_16;
int64_t rn_v_88 = rn_v_0.r_field_2;
int64_t rn_v_89 = rn_v_37;
int64_t rn_v_90 = INT64_C(0);
if ((_Bool)((((rn_e_2 = rn_v_34), (rn_e_3 = INT64_C(0)), rn_e_2 != rn_e_3) && ((((rn_e_4 = rn_v_0.r_field_3), (rn_e_5 = INT64_C(258)), rn_e_4 == rn_e_5) || ((rn_e_6 = rn_v_0.r_field_3), (rn_e_7 = INT64_C(269)), rn_e_6 == rn_e_7)))))) {
((rn_e_8 = INT64_C(15)), (rn_e_9 = rn_v_88), rn_fn_1(rn_e_8, rn_e_9));
return INT64_C(0);
}
int64_t rn_v_91 = rn_fn_15(INT64_C(40));
if ((_Bool)(rn_v_91)) {
rn_fn_17("(");
rn_v_90 = ((rn_e_10 = INT64_C(1)), (rn_e_11 = ((rn_e_12 = rn_v_86), (rn_e_13 = INT64_C(1)), rn_i64_add(rn_e_12, rn_e_13))), rn_fn_94(rn_e_10, rn_e_11));
rn_fn_16(INT64_C(41));
rn_fn_17(")");
}
else if ((_Bool)((((rn_e_14 = rn_v_0.r_field_3), (rn_e_15 = INT64_C(45)), rn_e_14 == rn_e_15) || ((rn_e_16 = rn_v_0.r_field_3), (rn_e_17 = INT64_C(33)), rn_e_16 == rn_e_17)))) {
int64_t rn_v_92 = rn_v_0.r_field_3;
rn_fn_12();
int64_t rn_v_93 = ((rn_e_18 = INT64_C(6)), (rn_e_19 = ((rn_e_20 = rn_v_86), (rn_e_21 = INT64_C(1)), rn_i64_add(rn_e_20, rn_e_21))), rn_fn_94(rn_e_18, rn_e_19));
if ((_Bool)(((rn_e_22 = rn_v_92), (rn_e_23 = INT64_C(45)), rn_e_22 == rn_e_23))) {
rn_v_90 = INT64_C(1);
if ((_Bool)(((rn_e_24 = rn_v_93), (rn_e_25 = INT64_C(6)), rn_e_24 == rn_e_25))) {
rn_v_90 = INT64_C(6);
((rn_e_26 = rn_v_87), (rn_e_27 = "(-"), rn_fn_21(rn_e_26, rn_e_27));
}
else {
((rn_e_28 = INT64_C(1)), (rn_e_29 = rn_v_93), (rn_e_30 = rn_v_88), rn_fn_40(rn_e_28, rn_e_29, rn_e_30));
((rn_e_31 = rn_v_87), (rn_e_32 = "rn_i64_neg("), rn_fn_21(rn_e_31, rn_e_32));
}
}
else {
rn_v_90 = INT64_C(2);
((rn_e_33 = INT64_C(2)), (rn_e_34 = rn_v_93), (rn_e_35 = rn_v_88), rn_fn_40(rn_e_33, rn_e_34, rn_e_35));
((rn_e_36 = rn_v_87), (rn_e_37 = "(!"), rn_fn_21(rn_e_36, rn_e_37));
}
rn_fn_17(")");
}
else if ((_Bool)(((rn_e_38 = rn_v_0.r_field_3), (rn_e_39 = INT64_C(257)), rn_e_38 == rn_e_39))) {
rn_v_90 = INT64_C(1);
rn_fn_17("INT64_C(");
rn_fn_18();
rn_fn_12();
rn_fn_17(")");
}
else if ((_Bool)(((rn_e_40 = rn_v_0.r_field_3), (rn_e_41 = INT64_C(269)), rn_e_40 == rn_e_41))) {
rn_v_90 = INT64_C(6);
rn_fn_17("strtod(\"");
rn_fn_18();
rn_fn_12();
rn_fn_17("\", NULL)");
}
else if ((_Bool)(((rn_e_42 = rn_v_0.r_field_3), (rn_e_43 = INT64_C(258)), rn_e_42 == rn_e_43))) {
rn_v_90 = INT64_C(3);
rn_fn_22();
rn_fn_12();
}
else if ((_Bool)(((rn_e_44 = rn_v_0.r_field_3), (rn_e_45 = INT64_C(91)), rn_e_44 == rn_e_45))) {
rn_v_90 = rn_fn_91(rn_v_86);
}
else if ((_Bool)(((rn_e_46 = rn_v_0.r_field_3), (rn_e_47 = INT64_C(256)), rn_e_46 == rn_e_47))) {
int64_t rn_v_92 = rn_fn_14("match");
int64_t rn_v_93 = rn_fn_14("unsafe");
int64_t rn_v_94 = rn_fn_14("true");
int64_t rn_v_95 = rn_fn_14("false");
if ((_Bool)(rn_v_92)) {
if ((_Bool)(((rn_e_48 = rn_v_34), (rn_e_49 = INT64_C(0)), rn_e_48 != rn_e_49))) {
((rn_e_50 = INT64_C(15)), (rn_e_51 = rn_v_88), rn_fn_1(rn_e_50, rn_e_51));
return INT64_C(0);
}
if ((_Bool)(rn_v_39)) {
((rn_e_52 = INT64_C(14)), (rn_e_53 = rn_v_88), rn_fn_1(rn_e_52, rn_e_53));
return INT64_C(0);
}
rn_v_90 = ((rn_e_54 = 1), (rn_e_55 = ((rn_e_56 = rn_v_86), (rn_e_57 = INT64_C(1)), rn_i64_add(rn_e_56, rn_e_57))), rn_fn_86(rn_e_54, rn_e_55));
}
else if ((_Bool)(rn_v_93)) {
if ((_Bool)(((rn_e_58 = rn_v_34), (rn_e_59 = INT64_C(0)), rn_e_58 != rn_e_59))) {
((rn_e_60 = INT64_C(15)), (rn_e_61 = rn_v_88), rn_fn_1(rn_e_60, rn_e_61));
return INT64_C(0);
}
rn_fn_12();
rn_fn_16(INT64_C(123));
rn_fn_17("(");
rn_v_36 = ((rn_e_62 = rn_v_36), (rn_e_63 = INT64_C(1)), rn_i64_add(rn_e_62, rn_e_63));
rn_v_90 = ((rn_e_64 = INT64_C(1)), (rn_e_65 = ((rn_e_66 = rn_v_86), (rn_e_67 = INT64_C(1)), rn_i64_add(rn_e_66, rn_e_67))), rn_fn_94(rn_e_64, rn_e_65));
rn_v_36 = ((rn_e_68 = rn_v_36), (rn_e_69 = INT64_C(1)), rn_i64_sub(rn_e_68, rn_e_69));
rn_fn_16(INT64_C(125));
rn_fn_17(")");
}
else if ((_Bool)((rn_v_94 || rn_v_95))) {
rn_v_90 = INT64_C(2);
if ((_Bool)(rn_v_94)) {
rn_fn_17("1");
}
else {
rn_fn_17("0");
}
rn_fn_12();
}
else {
int64_t rn_v_96 = rn_v_0.r_field_1;
int64_t rn_v_97 = INT64_C(0);
rn_v_97 = rn_fn_36();
if ((_Bool)(((rn_e_70 = rn_v_97), (rn_e_71 = INT64_C(0)), rn_e_70 == rn_e_71))) {
rn_v_97 = ((rn_e_72 = rn_v_88), (rn_e_73 = rn_v_96), rn_fn_32(rn_e_72, rn_e_73));
}
int64_t rn_v_98 = rn_v_16;
rn_fn_24(rn_v_97);
int64_t rn_v_99 = INT64_C(0);
if ((_Bool)((((rn_e_74 = rn_v_0.r_field_3), (rn_e_75 = INT64_C(266)), rn_e_74 == rn_e_75) || ((rn_e_76 = rn_v_0.r_field_3), (rn_e_77 = INT64_C(123)), rn_e_76 == rn_e_77)))) {
rn_v_99 = ((rn_e_78 = rn_v_88), (rn_e_79 = rn_v_96), rn_fn_46(rn_e_78, rn_e_79));
}
int64_t rn_v_100 = (((rn_e_80 = rn_v_0.r_field_3), (rn_e_81 = INT64_C(266)), rn_e_80 == rn_e_81) && rn_fn_34(rn_v_99));
if ((_Bool)(rn_v_100)) {
rn_v_16 = rn_v_98;
rn_v_97 = rn_fn_35(rn_v_99);
}
int64_t rn_v_101 = rn_fn_15(INT64_C(40));
if ((_Bool)((rn_v_100 && (!rn_v_101)))) {
rn_fn_2(INT64_C(2));
return INT64_C(0);
}
if ((_Bool)(rn_v_101)) {
rn_v_90 = ((rn_e_82 = rn_v_97), (rn_e_83 = ((rn_e_86 = rn_v_86), (rn_e_87 = INT64_C(1)), rn_i64_add(rn_e_86, rn_e_87))), (rn_e_84 = rn_v_88), (rn_e_85 = rn_v_98), rn_fn_45(rn_e_82, rn_e_83, rn_e_84, rn_e_85));
if ((_Bool)(((rn_e_88 = rn_v_90), (rn_e_89 = INT64_C(0)), rn_e_88 == rn_e_89))) {
((rn_e_90 = INT64_C(7)), (rn_e_91 = rn_v_88), rn_fn_1(rn_e_90, rn_e_91));
}
}
else {
rn_v_16 = rn_v_98;
if ((_Bool)((((rn_e_92 = rn_v_34), (rn_e_93 = INT64_C(0)), rn_e_92 != rn_e_93) && ((((rn_e_94 = rn_v_0.r_field_3), (rn_e_95 = INT64_C(266)), rn_e_94 == rn_e_95) || ((((rn_e_96 = rn_v_99), (rn_e_97 = INT64_C(0)), rn_e_96 != rn_e_97) && ((rn_e_98 = rn_v_0.r_field_3), (rn_e_99 = INT64_C(123)), rn_e_98 == rn_e_99)))))))) {
((rn_e_100 = INT64_C(15)), (rn_e_101 = rn_v_88), rn_fn_1(rn_e_100, rn_e_101));
return INT64_C(0);
}
if ((_Bool)(((rn_e_102 = rn_v_0.r_field_3), (rn_e_103 = INT64_C(266)), rn_e_102 == rn_e_103))) {
rn_fn_12();
rn_v_90 = ((rn_e_104 = rn_v_88), (rn_e_105 = rn_v_96), (rn_e_106 = ((rn_e_107 = rn_v_86), (rn_e_108 = INT64_C(1)), rn_i64_add(rn_e_107, rn_e_108))), rn_fn_59(rn_e_104, rn_e_105, rn_e_106));
}
else if ((_Bool)(((rn_v_75 && ((rn_e_109 = rn_v_99), (rn_e_110 = INT64_C(0)), rn_e_109 != rn_e_110)) && ((rn_e_111 = rn_v_0.r_field_3), (rn_e_112 = INT64_C(123)), rn_e_111 == rn_e_112)))) {
rn_fn_12();
((rn_e_113 = rn_v_99), (rn_e_114 = ((rn_e_115 = rn_v_86), (rn_e_116 = INT64_C(1)), rn_i64_add(rn_e_115, rn_e_116))), rn_fn_51(rn_e_113, rn_e_114));
rn_v_90 = rn_v_99;
}
else {
if ((_Bool)(rn_v_39)) {
((rn_e_117 = INT64_C(14)), (rn_e_118 = rn_v_88), rn_fn_1(rn_e_117, rn_e_118));
return INT64_C(0);
}
int64_t rn_v_102 = ((rn_e_119 = rn_v_88), (rn_e_120 = rn_v_96), rn_fn_27(rn_e_119, rn_e_120));
if ((_Bool)(((rn_e_121 = rn_v_102), (rn_e_122 = INT64_C(0)), rn_e_121 < rn_e_122))) {
((rn_e_123 = INT64_C(6)), (rn_e_124 = rn_v_88), rn_fn_1(rn_e_123, rn_e_124));
return INT64_C(0);
}
if ((_Bool)((((rn_e_125 = rn_v_34), (rn_e_126 = INT64_C(0)), rn_e_125 != rn_e_126) && ((rn_e_127 = rn_v_102), (rn_e_128 = rn_v_21), rn_e_127 < rn_e_128)))) {
((rn_e_129 = INT64_C(15)), (rn_e_130 = rn_v_88), rn_fn_1(rn_e_129, rn_e_130));
return INT64_C(0);
}
rn_fn_31(rn_v_102);
rn_v_90 = rn_fn_50(rn_array_get(rn_v_22, ((rn_e_133 = ((rn_e_131 = rn_v_102), (rn_e_132 = INT64_C(5)), rn_i64_mul(rn_e_131, rn_e_132))), (rn_e_134 = INT64_C(2)), rn_i64_add(rn_e_133, rn_e_134))));
int64_t rn_v_103 = rn_fn_15(INT64_C(91));
if ((_Bool)(rn_v_103)) {
if ((_Bool)(((rn_e_135 = rn_v_90), (rn_e_136 = INT64_C(7)), rn_e_135 == rn_e_136))) {
((rn_e_137 = rn_v_87), (rn_e_138 = "rn_frozen_get("), rn_fn_21(rn_e_137, rn_e_138));
}
else {
((rn_e_139 = INT64_C(4)), (rn_e_140 = rn_v_90), (rn_e_141 = rn_v_88), rn_fn_40(rn_e_139, rn_e_140, rn_e_141));
((rn_e_142 = rn_v_87), (rn_e_143 = "rn_array_get("), rn_fn_21(rn_e_142, rn_e_143));
}
rn_fn_17(", ");
int64_t rn_v_104 = rn_v_0.r_field_2;
int64_t rn_v_105 = ((rn_e_144 = INT64_C(1)), (rn_e_145 = ((rn_e_146 = rn_v_86), (rn_e_147 = INT64_C(1)), rn_i64_add(rn_e_146, rn_e_147))), rn_fn_94(rn_e_144, rn_e_145));
((rn_e_148 = INT64_C(1)), (rn_e_149 = rn_v_105), (rn_e_150 = rn_v_104), rn_fn_40(rn_e_148, rn_e_149, rn_e_150));
rn_fn_16(INT64_C(93));
rn_fn_17(")");
rn_v_90 = INT64_C(1);
}
}
}
}
}
else {
rn_fn_2(INT64_C(2));
}
while ((_Bool)(((rn_e_151 = rn_v_17), (rn_e_152 = INT64_C(0)), rn_e_151 == rn_e_152))) {
int64_t rn_v_92 = rn_v_0.r_field_3;
int64_t rn_v_93 = rn_v_0.r_field_2;
int64_t rn_v_94 = rn_fn_75(rn_v_92);
if ((_Bool)(((rn_e_153 = rn_v_94), (rn_e_154 = rn_v_85), rn_e_153 < rn_e_154))) {
break;
}
int64_t rn_v_95 = INT64_C(1);
if ((_Bool)(((rn_e_155 = rn_v_94), (rn_e_156 = INT64_C(2)), rn_e_155 <= rn_e_156))) {
rn_v_95 = INT64_C(2);
}
else if ((_Bool)(((rn_e_157 = rn_v_90), (rn_e_158 = INT64_C(6)), rn_e_157 == rn_e_158))) {
rn_v_95 = INT64_C(6);
}
int64_t rn_v_96 = (((rn_e_159 = rn_v_92), (rn_e_160 = INT64_C(260)), rn_e_159 == rn_e_160) || ((rn_e_161 = rn_v_92), (rn_e_162 = INT64_C(261)), rn_e_161 == rn_e_162));
int64_t rn_v_97 = rn_fn_54(rn_v_90);
if ((_Bool)((rn_v_96 && ((((((rn_e_163 = rn_v_90), (rn_e_164 = INT64_C(1)), rn_e_163 >= rn_e_164) && ((rn_e_165 = rn_v_90), (rn_e_166 = INT64_C(3)), rn_e_165 <= rn_e_166))) || ((((rn_e_167 = rn_v_90), (rn_e_168 = INT64_C(1024)), rn_e_167 > rn_e_168) && (!rn_v_97)))))))) {
rn_v_95 = rn_v_90;
}
((rn_e_169 = rn_v_95), (rn_e_170 = rn_v_90), (rn_e_171 = rn_v_93), rn_fn_40(rn_e_169, rn_e_170, rn_e_171));
if ((_Bool)(((rn_e_172 = rn_v_17), (rn_e_173 = INT64_C(0)), rn_e_172 != rn_e_173))) {
return INT64_C(0);
}
if ((_Bool)(((rn_e_174 = rn_v_94), (rn_e_175 = INT64_C(2)), rn_e_174 <= rn_e_175))) {
((rn_e_176 = rn_v_87), (rn_e_177 = "("), rn_fn_21(rn_e_176, rn_e_177));
rn_fn_17(" ");
rn_fn_18();
rn_fn_17(" ");
rn_fn_12();
int64_t rn_v_98 = ((rn_e_178 = ((rn_e_180 = rn_v_94), (rn_e_181 = INT64_C(1)), rn_i64_add(rn_e_180, rn_e_181))), (rn_e_179 = ((rn_e_182 = rn_v_86), (rn_e_183 = INT64_C(1)), rn_i64_add(rn_e_182, rn_e_183))), rn_fn_94(rn_e_178, rn_e_179));
((rn_e_184 = rn_v_95), (rn_e_185 = rn_v_98), (rn_e_186 = rn_v_93), rn_fn_40(rn_e_184, rn_e_185, rn_e_186));
if ((_Bool)(((rn_e_187 = rn_v_37), (rn_e_188 = rn_v_89), rn_e_187 != rn_e_188))) {
((rn_e_189 = INT64_C(13)), (rn_e_190 = rn_v_93), rn_fn_1(rn_e_189, rn_e_190));
}
rn_fn_17(")");
}
else {
int64_t rn_v_98 = rn_v_0.r_field_1;
int64_t rn_v_99 = ((rn_e_191 = INT64_C(2)), (rn_e_192 = rn_v_93), rn_fn_43(rn_e_191, rn_e_192));
if ((_Bool)(((rn_e_193 = rn_v_17), (rn_e_194 = INT64_C(0)), rn_e_193 != rn_e_194))) {
return INT64_C(0);
}
rn_array_set(rn_v_74, rn_v_99, rn_v_95);
rn_array_set(rn_v_74, ((rn_e_195 = rn_v_99), (rn_e_196 = INT64_C(1)), rn_i64_add(rn_e_195, rn_e_196)), rn_v_95);
int64_t rn_v_100 = rn_v_16;
rn_fn_17("((");
rn_fn_42(rn_v_99);
rn_fn_17(" = ");
((rn_e_197 = rn_v_87), (rn_e_198 = rn_v_100), rn_fn_88(rn_e_197, rn_e_198));
rn_fn_17("), (");
rn_fn_42(((rn_e_199 = rn_v_99), (rn_e_200 = INT64_C(1)), rn_i64_add(rn_e_199, rn_e_200)));
rn_fn_17(" = ");
rn_fn_12();
int64_t rn_v_101 = ((rn_e_201 = ((rn_e_203 = rn_v_94), (rn_e_204 = INT64_C(1)), rn_i64_add(rn_e_203, rn_e_204))), (rn_e_202 = ((rn_e_205 = rn_v_86), (rn_e_206 = INT64_C(1)), rn_i64_add(rn_e_205, rn_e_206))), rn_fn_94(rn_e_201, rn_e_202));
((rn_e_207 = rn_v_95), (rn_e_208 = rn_v_101), (rn_e_209 = rn_v_93), rn_fn_40(rn_e_207, rn_e_208, rn_e_209));
rn_fn_17("), ");
((rn_e_210 = rn_v_90), (rn_e_211 = rn_v_92), (rn_e_212 = rn_v_93), (rn_e_213 = rn_v_98), (rn_e_214 = rn_v_99), rn_fn_93(rn_e_210, rn_e_211, rn_e_212, rn_e_213, rn_e_214));
rn_fn_17(")");
}
if ((_Bool)(((rn_e_215 = rn_v_94), (rn_e_216 = INT64_C(3)), rn_e_215 <= rn_e_216))) {
rn_v_90 = INT64_C(2);
}
}
return rn_v_90;
rn_missing_return("bootstrap function");
return 0;
}
static void rn_fn_95(int64_t rn_v_85) {
int64_t rn_e_0;
int64_t rn_e_1;
int64_t rn_e_2;
int64_t rn_e_3;
int64_t rn_e_4;
int64_t rn_e_5;
int64_t rn_e_6;
int64_t rn_e_7;
int64_t rn_e_8;
int64_t rn_e_9;
int64_t rn_e_10;
int64_t rn_e_11;
int64_t rn_e_12;
int64_t rn_e_13;
int64_t rn_e_14;
int64_t rn_e_15;
int64_t rn_e_16;
int64_t rn_e_17;
int64_t rn_e_18;
int64_t rn_e_19;
int64_t rn_e_20;
int64_t rn_e_21;
int64_t rn_e_22;
int64_t rn_e_23;
int64_t rn_e_24;
int64_t rn_e_25;
int64_t rn_e_26;
int64_t rn_e_27;
int64_t rn_e_28;
int64_t rn_e_29;
int64_t rn_e_30;
int64_t rn_e_31;
int64_t rn_e_32;
int64_t rn_e_33;
int64_t rn_e_34;
int64_t rn_e_35;
int64_t rn_e_36;
int64_t rn_e_37;
int64_t rn_e_38;
int64_t rn_e_39;
int64_t rn_e_40;
int64_t rn_e_41;
int64_t rn_e_42;
int64_t rn_match_0;
rn_fn_12();
int64_t rn_v_86 = rn_fn_14("mut");
if ((_Bool)(rn_v_86)) {
rn_fn_12();
}
int64_t rn_v_87 = rn_v_0.r_field_2;
int64_t rn_v_88 = rn_v_0.r_field_1;
int64_t rn_v_89 = rn_fn_14("true");
int64_t rn_v_90 = rn_fn_14("false");
if ((_Bool)((rn_v_89 || rn_v_90))) {
rn_fn_2(INT64_C(6));
return;
}
rn_fn_16(INT64_C(256));
rn_fn_16(INT64_C(61));
int64_t rn_v_91 = INT64_C(0);
rn_v_91 = rn_v_25;
if ((_Bool)(((rn_e_0 = rn_v_85), (rn_e_1 = INT64_C(2)), rn_e_0 == rn_e_1))) {
rn_v_91 = ((rn_e_2 = rn_v_87), (rn_e_3 = rn_v_88), rn_fn_27(rn_e_2, rn_e_3));
if ((_Bool)(((rn_e_4 = rn_v_91), (rn_e_5 = INT64_C(0)), rn_e_4 < rn_e_5))) {
((rn_e_6 = INT64_C(6)), (rn_e_7 = rn_v_87), rn_fn_1(rn_e_6, rn_e_7));
return;
}
}
int64_t rn_v_92 = rn_v_16;
int64_t rn_v_93 = rn_v_77;
rn_fn_30(rn_v_91);
int64_t rn_v_94 = rn_v_16;
rn_fn_17(" = ");
int64_t rn_v_95 = rn_v_16;
int64_t rn_v_96 = INT64_C(0);
rn_v_76 = 1;
rn_v_96 = ((rn_e_8 = INT64_C(1)), (rn_e_9 = INT64_C(1)), rn_fn_94(rn_e_8, rn_e_9));
rn_v_76 = 0;
if ((_Bool)(((rn_e_10 = rn_v_96), (rn_e_11 = INT64_C(0)), rn_e_10 == rn_e_11))) {
((rn_e_12 = INT64_C(8)), (rn_e_13 = rn_v_87), rn_fn_1(rn_e_12, rn_e_13));
}
if ((_Bool)(((rn_e_14 = rn_v_17), (rn_e_15 = INT64_C(0)), rn_e_14 != rn_e_15))) {
return;
}
int64_t rn_v_97 = ((rn_e_16 = rn_v_96), (rn_e_17 = INT64_C(5)), rn_e_16 == rn_e_17);
if ((_Bool)(rn_v_97)) {
rn_v_96 = INT64_C(4);
}
int64_t rn_v_98 = ((rn_match_0 = rn_v_85), ((rn_match_0 == 0 || rn_match_0 == 1) ? 1 : ((rn_match_0 == 2) ? 0 : INT64_C(0))));
if ((_Bool)(((rn_e_18 = rn_v_85), (rn_e_19 = INT64_C(1)), rn_e_18 == rn_e_19))) {
rn_v_16 = rn_v_94;
rn_v_77 = rn_v_93;
}
else if ((_Bool)((((rn_e_20 = rn_array_get(rn_v_67, rn_v_96)), (rn_e_21 = INT64_C(0)), rn_e_20 != rn_e_21) && (!rn_v_97)))) {
int64_t rn_v_99 = rn_v_16;
rn_fn_63(rn_v_96);
rn_fn_17("(");
((rn_e_22 = rn_v_95), (rn_e_23 = rn_v_99), rn_fn_88(rn_e_22, rn_e_23));
rn_fn_17(")");
}
if ((_Bool)(rn_v_98)) {
int64_t rn_v_99 = ((rn_e_24 = rn_v_87), (rn_e_25 = rn_v_88), (rn_e_26 = rn_v_96), (rn_e_27 = rn_v_86), (rn_e_28 = rn_v_97), rn_fn_28(rn_e_24, rn_e_25, rn_e_26, rn_e_27, rn_e_28));
if ((_Bool)(((rn_e_29 = rn_v_99), (rn_e_30 = rn_v_91), rn_e_29 != rn_e_30))) {
((rn_e_31 = INT64_C(6)), (rn_e_32 = rn_v_87), rn_fn_1(rn_e_31, rn_e_32));
}
((rn_e_33 = rn_v_92), (rn_e_34 = rn_v_96), rn_fn_74(rn_e_33, rn_e_34));
}
rn_fn_16(INT64_C(59));
rn_fn_17(";\n");
((rn_e_35 = rn_v_92), (rn_e_36 = rn_v_93), rn_fn_92(rn_e_35, rn_e_36));
if ((_Bool)((((rn_e_37 = rn_v_85), (rn_e_38 = INT64_C(0)), rn_e_37 == rn_e_38) && ((rn_e_39 = rn_array_get(rn_v_67, rn_v_96)), (rn_e_40 = INT64_C(0)), rn_e_39 != rn_e_40)))) {
((rn_e_41 = rn_v_91), (rn_e_42 = rn_v_96), rn_fn_71(rn_e_41, rn_e_42));
}
}
static void rn_fn_96(void) {
int64_t rn_e_0;
int64_t rn_e_1;
int64_t rn_e_2;
int64_t rn_e_3;
int64_t rn_e_4;
int64_t rn_e_5;
int64_t rn_e_6;
int64_t rn_e_7;
int64_t rn_e_8;
int64_t rn_e_9;
int64_t rn_e_10;
int64_t rn_e_11;
int64_t rn_e_12;
int64_t rn_e_13;
int64_t rn_e_14;
int64_t rn_e_15;
int64_t rn_e_16;
int64_t rn_e_17;
int64_t rn_e_18;
int64_t rn_e_19;
int64_t rn_e_20;
int64_t rn_e_21;
int64_t rn_e_22;
int64_t rn_e_23;
int64_t rn_e_24;
int64_t rn_e_25;
int64_t rn_e_26;
int64_t rn_e_27;
int64_t rn_e_28;
int64_t rn_e_29;
int64_t rn_e_30;
int64_t rn_e_31;
int64_t rn_e_32;
int64_t rn_e_33;
int64_t rn_e_34;
int64_t rn_e_35;
int64_t rn_e_36;
int64_t rn_e_37;
int64_t rn_e_38;
int64_t rn_e_39;
int64_t rn_e_40;
int64_t rn_e_41;
int64_t rn_e_42;
int64_t rn_e_43;
int64_t rn_e_44;
int64_t rn_e_45;
int64_t rn_e_46;
int64_t rn_e_47;
const char *rn_e_48;
int64_t rn_e_49;
int64_t rn_e_50;
int64_t rn_e_51;
int64_t rn_e_52;
int64_t rn_e_53;
int64_t rn_e_54;
int64_t rn_e_55;
int64_t rn_e_56;
int64_t rn_e_57;
int64_t rn_e_58;
int64_t rn_e_59;
int64_t rn_e_60;
int64_t rn_e_61;
int64_t rn_e_62;
int64_t rn_e_63;
int64_t rn_e_64;
int64_t rn_e_65;
int64_t rn_e_66;
int64_t rn_e_67;
int64_t rn_e_68;
int64_t rn_e_69;
int64_t rn_e_70;
int64_t rn_e_71;
int64_t rn_e_72;
int64_t rn_e_73;
int64_t rn_e_74;
int64_t rn_e_75;
int64_t rn_v_85 = rn_v_0.r_field_2;
int64_t rn_v_86 = rn_v_0.r_field_1;
int64_t rn_v_87 = INT64_C(0);
rn_v_87 = rn_fn_36();
if ((_Bool)(((rn_e_0 = rn_v_87), (rn_e_1 = INT64_C(0)), rn_e_0 == rn_e_1))) {
rn_v_87 = ((rn_e_2 = rn_v_85), (rn_e_3 = rn_v_86), rn_fn_32(rn_e_2, rn_e_3));
}
int64_t rn_v_88 = rn_v_16;
int64_t rn_v_89 = rn_v_77;
rn_v_76 = 1;
rn_fn_24(rn_v_87);
int64_t rn_v_90 = INT64_C(0);
if ((_Bool)(((rn_e_4 = rn_v_0.r_field_3), (rn_e_5 = INT64_C(266)), rn_e_4 == rn_e_5))) {
rn_v_90 = ((rn_e_6 = rn_v_85), (rn_e_7 = rn_v_86), rn_fn_46(rn_e_6, rn_e_7));
}
int64_t rn_v_91 = (((rn_e_8 = rn_v_0.r_field_3), (rn_e_9 = INT64_C(266)), rn_e_8 == rn_e_9) && rn_fn_34(rn_v_90));
if ((_Bool)(rn_v_91)) {
rn_v_16 = rn_v_88;
rn_v_87 = rn_fn_35(rn_v_90);
}
int64_t rn_v_92 = rn_fn_15(INT64_C(40));
if ((_Bool)((rn_v_91 && (!rn_v_92)))) {
rn_fn_2(INT64_C(2));
return;
}
if ((_Bool)(rn_v_92)) {
int64_t rn_v_93 = ((rn_e_10 = rn_v_87), (rn_e_11 = INT64_C(1)), (rn_e_12 = rn_v_85), (rn_e_13 = rn_v_88), rn_fn_45(rn_e_10, rn_e_11, rn_e_12, rn_e_13));
if ((_Bool)(((rn_e_14 = rn_v_93), (rn_e_15 = INT64_C(5)), rn_e_14 == rn_e_15))) {
((rn_e_16 = INT64_C(8)), (rn_e_17 = rn_v_85), rn_fn_1(rn_e_16, rn_e_17));
}
}
else {
rn_v_16 = rn_v_88;
int64_t rn_v_93 = ((rn_e_18 = rn_v_85), (rn_e_19 = rn_v_86), rn_fn_27(rn_e_18, rn_e_19));
if ((_Bool)(((rn_e_20 = rn_v_93), (rn_e_21 = INT64_C(0)), rn_e_20 < rn_e_21))) {
((rn_e_22 = INT64_C(6)), (rn_e_23 = rn_v_85), rn_fn_1(rn_e_22, rn_e_23));
return;
}
if ((_Bool)((((rn_e_24 = rn_v_34), (rn_e_25 = INT64_C(0)), rn_e_24 != rn_e_25) && ((rn_e_26 = rn_v_93), (rn_e_27 = rn_v_21), rn_e_26 < rn_e_27)))) {
((rn_e_28 = INT64_C(15)), (rn_e_29 = rn_v_85), rn_fn_1(rn_e_28, rn_e_29));
return;
}
if ((_Bool)(((rn_e_34 = rn_array_get(rn_v_22, ((rn_e_32 = ((rn_e_30 = rn_v_93), (rn_e_31 = INT64_C(5)), rn_i64_mul(rn_e_30, rn_e_31))), (rn_e_33 = INT64_C(3)), rn_i64_add(rn_e_32, rn_e_33)))), (rn_e_35 = INT64_C(0)), rn_e_34 == rn_e_35))) {
((rn_e_36 = INT64_C(8)), (rn_e_37 = rn_v_85), rn_fn_1(rn_e_36, rn_e_37));
return;
}
rn_fn_31(rn_v_93);
int64_t rn_v_94 = ((rn_e_38 = rn_v_0.r_field_3), (rn_e_39 = INT64_C(46)), rn_e_38 == rn_e_39);
int64_t rn_v_95 = rn_fn_50(rn_array_get(rn_v_22, ((rn_e_42 = ((rn_e_40 = rn_v_93), (rn_e_41 = INT64_C(5)), rn_i64_mul(rn_e_40, rn_e_41))), (rn_e_43 = INT64_C(2)), rn_i64_add(rn_e_42, rn_e_43))));
int64_t rn_v_96 = rn_fn_15(INT64_C(91));
if ((_Bool)(rn_v_96)) {
((rn_e_44 = INT64_C(4)), (rn_e_45 = rn_v_95), (rn_e_46 = rn_v_85), rn_fn_40(rn_e_44, rn_e_45, rn_e_46));
((rn_e_47 = rn_v_88), (rn_e_48 = "rn_array_set("), rn_fn_21(rn_e_47, rn_e_48));
rn_fn_17(", ");
int64_t rn_v_97 = rn_v_0.r_field_2;
int64_t rn_v_98 = ((rn_e_49 = INT64_C(1)), (rn_e_50 = INT64_C(1)), rn_fn_94(rn_e_49, rn_e_50));
((rn_e_51 = INT64_C(1)), (rn_e_52 = rn_v_98), (rn_e_53 = rn_v_97), rn_fn_40(rn_e_51, rn_e_52, rn_e_53));
rn_fn_16(INT64_C(93));
rn_fn_16(INT64_C(61));
rn_fn_17(", ");
int64_t rn_v_99 = rn_v_0.r_field_2;
int64_t rn_v_100 = ((rn_e_54 = INT64_C(1)), (rn_e_55 = INT64_C(1)), rn_fn_94(rn_e_54, rn_e_55));
((rn_e_56 = INT64_C(1)), (rn_e_57 = rn_v_100), (rn_e_58 = rn_v_99), rn_fn_40(rn_e_56, rn_e_57, rn_e_58));
rn_fn_17(")");
}
else {
if ((_Bool)((((rn_e_59 = rn_v_95), (rn_e_60 = INT64_C(4)), rn_e_59 == rn_e_60) && (!rn_v_94)))) {
((rn_e_61 = INT64_C(8)), (rn_e_62 = rn_v_85), rn_fn_1(rn_e_61, rn_e_62));
return;
}
rn_fn_16(INT64_C(61));
if ((_Bool)(((rn_e_63 = rn_array_get(rn_v_67, rn_v_95)), (rn_e_64 = INT64_C(0)), rn_e_63 != rn_e_64))) {
int64_t rn_v_97 = rn_v_16;
rn_fn_64(rn_v_95);
rn_fn_17("(&");
((rn_e_65 = rn_v_88), (rn_e_66 = rn_v_97), rn_fn_88(rn_e_65, rn_e_66));
rn_fn_17(", ");
}
else {
rn_fn_17(" = ");
}
int64_t rn_v_97 = rn_v_0.r_field_2;
int64_t rn_v_98 = ((rn_e_67 = INT64_C(1)), (rn_e_68 = INT64_C(1)), rn_fn_94(rn_e_67, rn_e_68));
((rn_e_69 = rn_v_95), (rn_e_70 = rn_v_98), (rn_e_71 = rn_v_97), rn_fn_40(rn_e_69, rn_e_70, rn_e_71));
if ((_Bool)(((rn_e_72 = rn_array_get(rn_v_67, rn_v_95)), (rn_e_73 = INT64_C(0)), rn_e_72 != rn_e_73))) {
rn_fn_17(")");
}
}
}
rn_v_76 = 0;
rn_fn_16(INT64_C(59));
rn_fn_17(";\n");
((rn_e_74 = rn_v_88), (rn_e_75 = rn_v_89), rn_fn_92(rn_e_74, rn_e_75));
}
static void rn_fn_97(void) {
int64_t rn_e_0;
int64_t rn_e_1;
int64_t rn_e_2;
int64_t rn_e_3;
int64_t rn_e_4;
rn_fn_16(INT64_C(40));
int64_t rn_v_85 = rn_v_0.r_field_2;
rn_fn_17("(_Bool)(");
int64_t rn_v_86 = ((rn_e_0 = INT64_C(1)), (rn_e_1 = INT64_C(1)), rn_fn_94(rn_e_0, rn_e_1));
rn_fn_17(")");
((rn_e_2 = INT64_C(2)), (rn_e_3 = rn_v_86), (rn_e_4 = rn_v_85), rn_fn_40(rn_e_2, rn_e_3, rn_e_4));
rn_fn_16(INT64_C(41));
}
static void rn_fn_98(int64_t rn_v_85) {
int64_t rn_e_0;
int64_t rn_e_1;
int64_t rn_e_2;
int64_t rn_e_3;
int64_t rn_e_4;
int64_t rn_e_5;
int64_t rn_e_6;
int64_t rn_e_7;
int64_t rn_e_8;
int64_t rn_e_9;
int64_t rn_e_10;
int64_t rn_e_11;
int64_t rn_e_12;
int64_t rn_e_13;
int64_t rn_e_14;
int64_t rn_e_15;
int64_t rn_e_16;
int64_t rn_e_17;
int64_t rn_e_18;
int64_t rn_e_19;
int64_t rn_e_20;
int64_t rn_e_21;
int64_t rn_e_22;
int64_t rn_e_23;
int64_t rn_e_24;
int64_t rn_e_25;
int64_t rn_e_26;
int64_t rn_e_27;
int64_t rn_e_28;
int64_t rn_e_29;
int64_t rn_e_30;
int64_t rn_e_31;
rn_fn_12();
rn_fn_16(INT64_C(40));
int64_t rn_v_86 = rn_fn_14("let");
if ((_Bool)((!rn_v_86))) {
rn_fn_2(INT64_C(2));
return;
}
rn_fn_12();
int64_t rn_v_87 = rn_fn_14("mut");
if ((_Bool)((!rn_v_87))) {
rn_fn_2(INT64_C(8));
return;
}
rn_fn_12();
int64_t rn_v_88 = rn_v_0.r_field_2;
int64_t rn_v_89 = rn_v_0.r_field_1;
int64_t rn_v_90 = ((rn_e_0 = rn_v_88), (rn_e_1 = rn_v_89), rn_fn_27(rn_e_0, rn_e_1));
int64_t rn_v_91 = rn_fn_14("true");
int64_t rn_v_92 = rn_fn_14("false");
if ((_Bool)(((((rn_e_2 = rn_v_90), (rn_e_3 = INT64_C(0)), rn_e_2 >= rn_e_3) || rn_v_91) || rn_v_92))) {
rn_fn_2(INT64_C(6));
return;
}
rn_fn_16(INT64_C(256));
rn_fn_16(INT64_C(61));
int64_t rn_v_93 = rn_v_25;
rn_fn_17("for (int64_t ");
rn_fn_30(rn_v_93);
rn_fn_17(" = ");
int64_t rn_v_94 = rn_v_0.r_field_2;
int64_t rn_v_95 = ((rn_e_4 = INT64_C(1)), (rn_e_5 = INT64_C(1)), rn_fn_94(rn_e_4, rn_e_5));
((rn_e_6 = INT64_C(1)), (rn_e_7 = rn_v_95), (rn_e_8 = rn_v_94), rn_fn_40(rn_e_6, rn_e_7, rn_e_8));
rn_fn_16(INT64_C(59));
rn_fn_17("; ");
if ((_Bool)(((rn_e_9 = rn_v_17), (rn_e_10 = INT64_C(0)), rn_e_9 != rn_e_10))) {
return;
}
int64_t rn_v_96 = ((rn_e_11 = rn_v_88), (rn_e_12 = rn_v_89), (rn_e_13 = INT64_C(1)), (rn_e_14 = 1), (rn_e_15 = 0), rn_fn_28(rn_e_11, rn_e_12, rn_e_13, rn_e_14, rn_e_15));
int64_t rn_v_97 = rn_v_0.r_field_2;
rn_fn_17("(_Bool)(");
int64_t rn_v_98 = ((rn_e_16 = INT64_C(1)), (rn_e_17 = INT64_C(1)), rn_fn_94(rn_e_16, rn_e_17));
rn_fn_17(")");
((rn_e_18 = INT64_C(2)), (rn_e_19 = rn_v_98), (rn_e_20 = rn_v_97), rn_fn_40(rn_e_18, rn_e_19, rn_e_20));
rn_fn_16(INT64_C(59));
rn_fn_17("; ");
int64_t rn_v_99 = ((rn_e_21 = rn_v_88), (rn_e_22 = rn_v_89), (rn_e_23 = rn_v_0.r_field_2), (rn_e_24 = rn_v_0.r_field_1), rn_fn_26(rn_e_21, rn_e_22, rn_e_23, rn_e_24));
if ((_Bool)((!rn_v_99))) {
rn_fn_2(INT64_C(9));
}
rn_fn_16(INT64_C(256));
rn_fn_16(INT64_C(61));
rn_fn_31(rn_v_96);
rn_fn_17(" = ");
int64_t rn_v_100 = rn_v_0.r_field_2;
int64_t rn_v_101 = ((rn_e_25 = INT64_C(1)), (rn_e_26 = INT64_C(1)), rn_fn_94(rn_e_25, rn_e_26));
((rn_e_27 = INT64_C(1)), (rn_e_28 = rn_v_101), (rn_e_29 = rn_v_100), rn_fn_40(rn_e_27, rn_e_28, rn_e_29));
rn_fn_16(INT64_C(41));
rn_fn_17(") ");
rn_fn_104(((rn_e_30 = rn_v_85), (rn_e_31 = INT64_C(1)), rn_i64_add(rn_e_30, rn_e_31)));
rn_v_25 = rn_v_93;
}
static void rn_fn_99(int64_t rn_v_85) {
int64_t rn_e_0;
int64_t rn_e_1;
int64_t rn_e_2;
int64_t rn_e_3;
int64_t rn_e_4;
int64_t rn_e_5;
int64_t rn_e_6;
int64_t rn_e_7;
int64_t rn_e_8;
int64_t rn_e_9;
int64_t rn_e_10;
int64_t rn_e_11;
int64_t rn_e_12;
int64_t rn_e_13;
int64_t rn_e_14;
int64_t rn_e_15;
int64_t rn_e_16;
int64_t rn_e_17;
int64_t rn_e_18;
int64_t rn_e_19;
int64_t rn_e_20;
int64_t rn_e_21;
int64_t rn_e_22;
int64_t rn_e_23;
int64_t rn_v_86 = INT64_C(0);
rn_v_86 = rn_v_82;
while ((_Bool)((((rn_e_0 = rn_v_86), (rn_e_1 = rn_v_85), rn_e_0 > rn_e_1) && ((rn_e_2 = rn_v_17), (rn_e_3 = INT64_C(0)), rn_e_2 == rn_e_3)))) {
rn_v_86 = ((rn_e_4 = rn_v_86), (rn_e_5 = INT64_C(1)), rn_i64_sub(rn_e_4, rn_e_5));
int64_t rn_v_87 = rn_array_get(rn_v_79, ((rn_e_6 = rn_v_86), (rn_e_7 = INT64_C(2)), rn_i64_mul(rn_e_6, rn_e_7)));
int64_t rn_v_88 = rn_array_get(rn_v_79, ((rn_e_10 = ((rn_e_8 = rn_v_86), (rn_e_9 = INT64_C(2)), rn_i64_mul(rn_e_8, rn_e_9))), (rn_e_11 = INT64_C(1)), rn_i64_add(rn_e_10, rn_e_11)));
if ((_Bool)(((rn_e_16 = ((rn_e_14 = ((rn_e_12 = rn_v_16), (rn_e_13 = rn_v_88), rn_i64_add(rn_e_12, rn_e_13))), (rn_e_15 = rn_v_87), rn_i64_sub(rn_e_14, rn_e_15))), (rn_e_17 = INT64_C(1000000)), rn_e_16 > rn_e_17))) {
rn_fn_2(INT64_C(3));
return;
}
int64_t rn_v_89 = INT64_C(0);
rn_v_89 = rn_v_87;
while ((_Bool)(((rn_e_18 = rn_v_89), (rn_e_19 = rn_v_88), rn_e_18 < rn_e_19))) {
rn_array_set(rn_v_14, rn_v_16, rn_array_get(rn_v_78, rn_v_89));
rn_v_16 = ((rn_e_20 = rn_v_16), (rn_e_21 = INT64_C(1)), rn_i64_add(rn_e_20, rn_e_21));
rn_v_89 = ((rn_e_22 = rn_v_89), (rn_e_23 = INT64_C(1)), rn_i64_add(rn_e_22, rn_e_23));
}
}
}
static void rn_fn_100(int64_t rn_v_85) {
int64_t rn_v_86 = rn_v_44;
int64_t rn_v_87 = rn_v_82;
int64_t rn_v_88 = rn_v_81;
rn_v_44 = rn_v_25;
rn_fn_17("{\n");
rn_fn_108(rn_v_85);
rn_fn_99(rn_v_87);
rn_v_82 = rn_v_87;
rn_v_81 = rn_v_88;
rn_v_25 = rn_v_44;
rn_v_44 = rn_v_86;
rn_fn_17("}\n");
}
static void rn_fn_101(int64_t rn_v_85) {
int64_t rn_e_0;
int64_t rn_e_1;
int64_t rn_e_2;
int64_t rn_e_3;
int64_t rn_e_4;
int64_t rn_e_5;
int64_t rn_e_6;
int64_t rn_e_7;
int64_t rn_e_8;
int64_t rn_e_9;
int64_t rn_e_10;
int64_t rn_e_11;
int64_t rn_e_12;
int64_t rn_e_13;
int64_t rn_e_14;
int64_t rn_e_15;
int64_t rn_e_16;
int64_t rn_e_17;
if ((_Bool)(((((rn_e_0 = rn_v_83), (rn_e_1 = INT64_C(16)), rn_e_0 >= rn_e_1) || ((rn_e_2 = rn_v_85), (rn_e_3 = INT64_C(64)), rn_e_2 >= rn_e_3)) || ((rn_e_4 = rn_v_82), (rn_e_5 = INT64_C(4096)), rn_e_4 >= rn_e_5)))) {
rn_fn_2(INT64_C(3));
return;
}
rn_fn_12();
int64_t rn_v_86 = rn_v_16;
int64_t rn_v_87 = rn_v_84;
rn_v_84 = rn_v_45;
rn_v_83 = ((rn_e_6 = rn_v_83), (rn_e_7 = INT64_C(1)), rn_i64_add(rn_e_6, rn_e_7));
if ((_Bool)(((rn_e_8 = rn_v_0.r_field_3), (rn_e_9 = INT64_C(123)), rn_e_8 == rn_e_9))) {
rn_fn_109(((rn_e_10 = rn_v_85), (rn_e_11 = INT64_C(1)), rn_i64_add(rn_e_10, rn_e_11)));
if ((_Bool)(((rn_e_12 = rn_v_0.r_field_3), (rn_e_13 = INT64_C(59)), rn_e_12 == rn_e_13))) {
rn_fn_12();
}
}
else {
rn_fn_100(((rn_e_14 = rn_v_85), (rn_e_15 = INT64_C(1)), rn_i64_add(rn_e_14, rn_e_15)));
}
rn_v_83 = ((rn_e_16 = rn_v_83), (rn_e_17 = INT64_C(1)), rn_i64_sub(rn_e_16, rn_e_17));
rn_v_84 = rn_v_87;
rn_fn_102(rn_v_86);
}
static void rn_fn_102(int64_t rn_v_85) {
int64_t rn_e_0;
int64_t rn_e_1;
int64_t rn_e_2;
int64_t rn_e_3;
int64_t rn_e_4;
int64_t rn_e_5;
int64_t rn_e_6;
int64_t rn_e_7;
int64_t rn_e_8;
int64_t rn_e_9;
int64_t rn_e_10;
int64_t rn_e_11;
int64_t rn_e_12;
int64_t rn_e_13;
int64_t rn_e_14;
int64_t rn_e_15;
int64_t rn_e_16;
int64_t rn_e_17;
int64_t rn_e_18;
int64_t rn_e_19;
int64_t rn_e_20;
int64_t rn_e_21;
int64_t rn_e_22;
int64_t rn_e_23;
if ((_Bool)(((rn_e_0 = rn_v_17), (rn_e_1 = INT64_C(0)), rn_e_0 != rn_e_1))) {
return;
}
if ((_Bool)(((rn_e_6 = ((rn_e_4 = ((rn_e_2 = rn_v_81), (rn_e_3 = rn_v_16), rn_i64_add(rn_e_2, rn_e_3))), (rn_e_5 = rn_v_85), rn_i64_sub(rn_e_4, rn_e_5))), (rn_e_7 = INT64_C(1000000)), rn_e_6 > rn_e_7))) {
rn_fn_2(INT64_C(3));
return;
}
if ((_Bool)(((rn_e_8 = rn_v_82), (rn_e_9 = INT64_C(4096)), rn_e_8 >= rn_e_9))) {
rn_fn_2(INT64_C(3));
return;
}
int64_t rn_v_86 = rn_v_81;
int64_t rn_v_87 = INT64_C(0);
rn_v_87 = rn_v_85;
while ((_Bool)(((rn_e_10 = rn_v_87), (rn_e_11 = rn_v_16), rn_e_10 < rn_e_11))) {
rn_array_set(rn_v_78, rn_v_81, rn_array_get(rn_v_14, rn_v_87));
rn_v_81 = ((rn_e_12 = rn_v_81), (rn_e_13 = INT64_C(1)), rn_i64_add(rn_e_12, rn_e_13));
rn_v_87 = ((rn_e_14 = rn_v_87), (rn_e_15 = INT64_C(1)), rn_i64_add(rn_e_14, rn_e_15));
}
rn_v_16 = rn_v_85;
rn_array_set(rn_v_79, ((rn_e_16 = rn_v_82), (rn_e_17 = INT64_C(2)), rn_i64_mul(rn_e_16, rn_e_17)), rn_v_86);
rn_array_set(rn_v_79, ((rn_e_20 = ((rn_e_18 = rn_v_82), (rn_e_19 = INT64_C(2)), rn_i64_mul(rn_e_18, rn_e_19))), (rn_e_21 = INT64_C(1)), rn_i64_add(rn_e_20, rn_e_21)), rn_v_81);
rn_v_82 = ((rn_e_22 = rn_v_82), (rn_e_23 = INT64_C(1)), rn_i64_add(rn_e_22, rn_e_23));
}
static void rn_fn_103(int64_t rn_v_85) {
int64_t rn_e_0;
int64_t rn_e_1;
int64_t rn_e_2;
int64_t rn_e_3;
int64_t rn_e_4;
int64_t rn_e_5;
int64_t rn_e_6;
int64_t rn_e_7;
int64_t rn_e_8;
int64_t rn_e_9;
int64_t rn_e_10;
int64_t rn_e_11;
int64_t rn_e_12;
int64_t rn_e_13;
int64_t rn_e_14;
int64_t rn_e_15;
int64_t rn_e_16;
int64_t rn_e_17;
int64_t rn_e_18;
int64_t rn_e_19;
int64_t rn_e_20;
int64_t rn_e_21;
int64_t rn_e_22;
if ((_Bool)(((rn_e_0 = rn_v_83), (rn_e_1 = INT64_C(0)), rn_e_0 != rn_e_1))) {
((rn_e_2 = INT64_C(9)), (rn_e_3 = rn_v_85), rn_fn_1(rn_e_2, rn_e_3));
return;
}
rn_fn_12();
if ((_Bool)(((rn_e_4 = rn_v_0.r_field_3), (rn_e_5 = INT64_C(59)), rn_e_4 == rn_e_5))) {
if ((_Bool)(((rn_e_6 = rn_v_46), (rn_e_7 = INT64_C(0)), rn_e_6 != rn_e_7))) {
((rn_e_8 = INT64_C(9)), (rn_e_9 = rn_v_85), rn_fn_1(rn_e_8, rn_e_9));
return;
}
rn_fn_16(INT64_C(59));
rn_fn_99(INT64_C(0));
rn_fn_17("return;\n");
return;
}
if ((_Bool)(((rn_e_10 = rn_v_46), (rn_e_11 = INT64_C(0)), rn_e_10 == rn_e_11))) {
((rn_e_12 = INT64_C(9)), (rn_e_13 = rn_v_85), rn_fn_1(rn_e_12, rn_e_13));
return;
}
int64_t rn_v_86 = ((rn_e_14 = rn_v_82), (rn_e_15 = INT64_C(0)), rn_e_14 != rn_e_15);
if ((_Bool)(rn_v_86)) {
rn_fn_17("{\n");
((rn_e_16 = rn_v_16), (rn_e_17 = rn_v_46), rn_fn_74(rn_e_16, rn_e_17));
rn_fn_17("rn_return = ");
}
else {
rn_fn_17("return ");
}
int64_t rn_v_87 = ((rn_e_18 = INT64_C(1)), (rn_e_19 = INT64_C(1)), rn_fn_94(rn_e_18, rn_e_19));
((rn_e_20 = rn_v_46), (rn_e_21 = rn_v_87), (rn_e_22 = rn_v_85), rn_fn_40(rn_e_20, rn_e_21, rn_e_22));
rn_v_47 = 1;
rn_fn_16(INT64_C(59));
rn_fn_17(";\n");
if ((_Bool)(rn_v_86)) {
rn_fn_99(INT64_C(0));
rn_fn_17("return rn_return;\n}\n");
}
}
static void rn_fn_104(int64_t rn_v_85) {
int64_t rn_e_0;
int64_t rn_e_1;
int64_t rn_e_2;
int64_t rn_e_3;
int64_t rn_e_4;
int64_t rn_e_5;
int64_t rn_e_6;
int64_t rn_e_7;
int64_t rn_e_8;
int64_t rn_e_9;
if ((_Bool)(((rn_e_0 = rn_v_45), (rn_e_1 = INT64_C(64)), rn_e_0 >= rn_e_1))) {
rn_fn_2(INT64_C(3));
return;
}
rn_array_set(rn_v_80, rn_v_45, rn_v_82);
rn_v_45 = ((rn_e_2 = rn_v_45), (rn_e_3 = INT64_C(1)), rn_i64_add(rn_e_2, rn_e_3));
if ((_Bool)(((rn_e_4 = rn_v_34), (rn_e_5 = INT64_C(0)), rn_e_4 != rn_e_5))) {
rn_fn_17("{ rn_amber_step();\n");
}
rn_fn_109(rn_v_85);
if ((_Bool)(((rn_e_6 = rn_v_34), (rn_e_7 = INT64_C(0)), rn_e_6 != rn_e_7))) {
rn_fn_17("}\n");
}
rn_v_45 = ((rn_e_8 = rn_v_45), (rn_e_9 = INT64_C(1)), rn_i64_sub(rn_e_8, rn_e_9));
}
static void rn_fn_105(int64_t rn_v_85) {
int64_t rn_e_0;
int64_t rn_e_1;
int64_t rn_e_2;
int64_t rn_e_3;
int64_t rn_e_4;
const char *rn_e_5;
int64_t rn_e_6;
int64_t rn_e_7;
int64_t rn_e_8;
const char *rn_e_9;
int64_t rn_e_10;
int64_t rn_e_11;
int64_t rn_e_12;
const char *rn_e_13;
int64_t rn_e_14;
int64_t rn_e_15;
int64_t rn_e_16;
const char *rn_e_17;
int64_t rn_e_18;
int64_t rn_e_19;
int64_t rn_e_20;
int64_t rn_e_21;
rn_fn_12();
rn_fn_16(INT64_C(40));
int64_t rn_v_86 = rn_v_16;
int64_t rn_v_87 = rn_v_77;
rn_v_76 = (!rn_v_39);
int64_t rn_v_88 = ((rn_e_0 = INT64_C(1)), (rn_e_1 = INT64_C(1)), rn_fn_94(rn_e_0, rn_e_1));
rn_v_76 = 0;
if ((_Bool)(((rn_e_2 = rn_v_88), (rn_e_3 = INT64_C(3)), rn_e_2 == rn_e_3))) {
((rn_e_4 = rn_v_86), (rn_e_5 = "rn_print_str("), rn_fn_21(rn_e_4, rn_e_5));
}
else if ((_Bool)(((rn_e_6 = rn_v_88), (rn_e_7 = INT64_C(2)), rn_e_6 == rn_e_7))) {
((rn_e_8 = rn_v_86), (rn_e_9 = "rn_print_bool("), rn_fn_21(rn_e_8, rn_e_9));
}
else if ((_Bool)(((rn_e_10 = rn_v_88), (rn_e_11 = INT64_C(1)), rn_e_10 == rn_e_11))) {
((rn_e_12 = rn_v_86), (rn_e_13 = "rn_print_i64("), rn_fn_21(rn_e_12, rn_e_13));
}
else if ((_Bool)(((rn_e_14 = rn_v_88), (rn_e_15 = INT64_C(6)), rn_e_14 == rn_e_15))) {
((rn_e_16 = rn_v_86), (rn_e_17 = "rn_print_f64("), rn_fn_21(rn_e_16, rn_e_17));
}
else {
((rn_e_18 = INT64_C(7)), (rn_e_19 = rn_v_85), rn_fn_1(rn_e_18, rn_e_19));
}
rn_fn_16(INT64_C(41));
rn_fn_16(INT64_C(59));
rn_fn_17(");\n");
((rn_e_20 = rn_v_86), (rn_e_21 = rn_v_87), rn_fn_92(rn_e_20, rn_e_21));
}
static void rn_fn_106(int64_t rn_v_85, int64_t rn_v_86) {
int64_t rn_e_0;
int64_t rn_e_1;
int64_t rn_e_2;
int64_t rn_e_3;
int64_t rn_e_4;
int64_t rn_e_5;
int64_t rn_e_6;
int64_t rn_e_7;
int64_t rn_e_8;
int64_t rn_e_9;
int64_t rn_e_10;
int64_t rn_e_11;
int64_t rn_e_12;
int64_t rn_e_13;
int64_t rn_e_14;
int64_t rn_e_15;
int64_t rn_e_16;
int64_t rn_e_17;
int64_t rn_e_18;
int64_t rn_e_19;
int64_t rn_e_20;
int64_t rn_e_21;
int64_t rn_e_22;
int64_t rn_e_23;
int64_t rn_e_24;
int64_t rn_e_25;
int64_t rn_e_26;
int64_t rn_e_27;
int64_t rn_e_28;
int64_t rn_e_29;
int64_t rn_e_30;
int64_t rn_e_31;
int64_t rn_e_32;
int64_t rn_e_33;
if ((_Bool)((((!rn_v_20) || ((rn_e_0 = rn_v_85), (rn_e_1 = INT64_C(1)), rn_e_0 != rn_e_1)) || ((rn_e_2 = rn_v_83), (rn_e_3 = INT64_C(0)), rn_e_2 != rn_e_3)))) {
((rn_e_4 = INT64_C(14)), (rn_e_5 = rn_v_86), rn_fn_1(rn_e_4, rn_e_5));
return;
}
if ((_Bool)(((rn_e_6 = rn_v_40), (rn_e_7 = INT64_C(64)), rn_e_6 >= rn_e_7))) {
((rn_e_8 = INT64_C(3)), (rn_e_9 = rn_v_86), rn_fn_1(rn_e_8, rn_e_9));
return;
}
rn_fn_12();
rn_fn_16(INT64_C(123));
int64_t rn_v_87 = rn_v_16;
rn_fn_17("static void *rn_worker_");
rn_fn_29(rn_v_40);
rn_fn_17("(void *unused) {\n(void)unused;\n");
int64_t rn_v_88 = rn_v_16;
int64_t rn_v_89 = rn_v_73;
rn_v_39 = 1;
while ((_Bool)((((rn_e_10 = rn_v_17), (rn_e_11 = INT64_C(0)), rn_e_10 == rn_e_11) && ((rn_e_12 = rn_v_0.r_field_3), (rn_e_13 = INT64_C(125)), rn_e_12 != rn_e_13)))) {
int64_t rn_v_90 = rn_fn_14("print");
if ((_Bool)((!rn_v_90))) {
rn_fn_2(INT64_C(14));
break;
}
rn_fn_105(rn_v_0.r_field_2);
}
rn_v_39 = 0;
rn_fn_16(INT64_C(125));
rn_fn_17("return NULL;\n}\n");
((rn_e_14 = rn_v_88), (rn_e_15 = rn_v_89), rn_fn_44(rn_e_14, rn_e_15));
rn_v_73 = rn_v_89;
if ((_Bool)(((rn_e_16 = rn_v_17), (rn_e_17 = INT64_C(0)), rn_e_16 != rn_e_17))) {
return;
}
if ((_Bool)(((rn_e_22 = ((rn_e_20 = ((rn_e_18 = rn_v_41), (rn_e_19 = rn_v_16), rn_i64_add(rn_e_18, rn_e_19))), (rn_e_21 = rn_v_87), rn_i64_sub(rn_e_20, rn_e_21))), (rn_e_23 = INT64_C(1000000)), rn_e_22 > rn_e_23))) {
((rn_e_24 = INT64_C(3)), (rn_e_25 = rn_v_86), rn_fn_1(rn_e_24, rn_e_25));
return;
}
int64_t rn_v_90 = INT64_C(0);
rn_v_90 = rn_v_87;
while ((_Bool)(((rn_e_26 = rn_v_90), (rn_e_27 = rn_v_16), rn_e_26 < rn_e_27))) {
rn_array_set(rn_v_42, rn_v_41, rn_array_get(rn_v_14, rn_v_90));
rn_v_41 = ((rn_e_28 = rn_v_41), (rn_e_29 = INT64_C(1)), rn_i64_add(rn_e_28, rn_e_29));
rn_v_90 = ((rn_e_30 = rn_v_90), (rn_e_31 = INT64_C(1)), rn_i64_add(rn_e_30, rn_e_31));
}
rn_v_16 = rn_v_87;
rn_fn_17("if (rn_spawn(&rn_tasks[");
rn_fn_29(rn_v_40);
rn_fn_17("], rn_worker_");
rn_fn_29(rn_v_40);
rn_fn_17(") != 0) {\nrn_task_failed = 1;\n");
rn_fn_99(INT64_C(0));
rn_fn_17("return;\n}\n");
rn_v_40 = ((rn_e_32 = rn_v_40), (rn_e_33 = INT64_C(1)), rn_i64_add(rn_e_32, rn_e_33));
}
static void rn_fn_107(int64_t rn_v_85) {
int64_t rn_e_0;
int64_t rn_e_1;
int64_t rn_e_2;
int64_t rn_e_3;
int64_t rn_e_4;
int64_t rn_e_5;
int64_t rn_e_6;
int64_t rn_e_7;
int64_t rn_e_8;
int64_t rn_e_9;
int64_t rn_e_10;
int64_t rn_e_11;
int64_t rn_e_12;
int64_t rn_e_13;
int64_t rn_e_14;
int64_t rn_e_15;
int64_t rn_e_16;
int64_t rn_e_17;
int64_t rn_e_18;
int64_t rn_e_19;
int64_t rn_e_20;
int64_t rn_e_21;
if ((_Bool)((((rn_e_0 = rn_v_40), (rn_e_1 = INT64_C(0)), rn_e_0 == rn_e_1) || ((rn_e_2 = rn_v_17), (rn_e_3 = INT64_C(0)), rn_e_2 != rn_e_3)))) {
return;
}
int64_t rn_v_86 = rn_v_16;
if ((_Bool)(((rn_e_4 = rn_v_31), (rn_e_5 = INT64_C(0)), rn_e_4 != rn_e_5))) {
rn_fn_17("#ifndef RN_AMBER_STAGE\n");
}
rn_fn_17("static rn_task rn_tasks[");
rn_fn_29(rn_v_40);
rn_fn_17("];\nstatic int rn_task_failed;\n");
if ((_Bool)(((rn_e_8 = ((rn_e_6 = rn_v_16), (rn_e_7 = rn_v_41), rn_i64_add(rn_e_6, rn_e_7))), (rn_e_9 = INT64_C(1000000)), rn_e_8 > rn_e_9))) {
rn_fn_2(INT64_C(3));
return;
}
int64_t rn_v_87 = INT64_C(0);
while ((_Bool)((((rn_e_10 = rn_v_87), (rn_e_11 = rn_v_41), rn_e_10 < rn_e_11) && ((rn_e_12 = rn_v_17), (rn_e_13 = INT64_C(0)), rn_e_12 == rn_e_13)))) {
rn_array_set(rn_v_14, rn_v_16, rn_array_get(rn_v_42, rn_v_87));
rn_v_16 = ((rn_e_14 = rn_v_16), (rn_e_15 = INT64_C(1)), rn_i64_add(rn_e_14, rn_e_15));
rn_v_87 = ((rn_e_16 = rn_v_87), (rn_e_17 = INT64_C(1)), rn_i64_add(rn_e_16, rn_e_17));
}
if ((_Bool)(((rn_e_18 = rn_v_31), (rn_e_19 = INT64_C(0)), rn_e_18 != rn_e_19))) {
rn_fn_17("#endif /* RN_AMBER_STAGE */\n");
}
((rn_e_20 = rn_v_85), (rn_e_21 = rn_v_86), rn_fn_88(rn_e_20, rn_e_21));
}
static void rn_fn_108(int64_t rn_v_85) {
int64_t rn_e_0;
int64_t rn_e_1;
int64_t rn_e_2;
int64_t rn_e_3;
int64_t rn_e_4;
int64_t rn_e_5;
int64_t rn_e_6;
int64_t rn_e_7;
int64_t rn_e_8;
int64_t rn_e_9;
int64_t rn_e_10;
int64_t rn_e_11;
int64_t rn_e_12;
int64_t rn_e_13;
int64_t rn_e_14;
int64_t rn_e_15;
int64_t rn_e_16;
int64_t rn_e_17;
int64_t rn_e_18;
int64_t rn_e_19;
int64_t rn_e_20;
int64_t rn_e_21;
int64_t rn_e_22;
int64_t rn_e_23;
int64_t rn_e_24;
int64_t rn_e_25;
int64_t rn_e_26;
int64_t rn_e_27;
int64_t rn_e_28;
int64_t rn_e_29;
int64_t rn_v_86 = rn_v_0.r_field_2;
int64_t rn_v_87 = rn_fn_14("let");
int64_t rn_v_88 = rn_fn_14("if");
int64_t rn_v_89 = rn_fn_14("while");
int64_t rn_v_90 = rn_fn_14("for");
int64_t rn_v_91 = rn_fn_14("return");
int64_t rn_v_92 = rn_fn_14("break");
int64_t rn_v_93 = rn_fn_14("continue");
int64_t rn_v_94 = rn_fn_14("print");
int64_t rn_v_95 = rn_fn_14("match");
int64_t rn_v_96 = rn_fn_14("defer");
int64_t rn_v_97 = rn_fn_14("spawn");
if ((_Bool)((((rn_e_0 = rn_v_34), (rn_e_1 = INT64_C(0)), rn_e_0 != rn_e_1) && ((((rn_v_94 || rn_v_95) || rn_v_96) || rn_v_97))))) {
((rn_e_2 = INT64_C(15)), (rn_e_3 = rn_v_86), rn_fn_1(rn_e_2, rn_e_3));
return;
}
if ((_Bool)(((rn_e_4 = rn_v_34), (rn_e_5 = INT64_C(0)), rn_e_4 != rn_e_5))) {
rn_fn_17("rn_amber_step();\n");
}
if ((_Bool)(rn_v_87)) {
rn_fn_95(INT64_C(0));
}
else if ((_Bool)(rn_v_88)) {
rn_fn_110(rn_v_85);
}
else if ((_Bool)(rn_v_90)) {
rn_fn_98(rn_v_85);
}
else if ((_Bool)(rn_v_95)) {
int64_t rn_v_98 = ((rn_e_6 = 0), (rn_e_7 = ((rn_e_8 = rn_v_85), (rn_e_9 = INT64_C(1)), rn_i64_add(rn_e_8, rn_e_9))), rn_fn_86(rn_e_6, rn_e_7));
}
else if ((_Bool)(rn_v_96)) {
rn_fn_101(rn_v_85);
}
else if ((_Bool)(rn_v_97)) {
((rn_e_10 = rn_v_85), (rn_e_11 = rn_v_86), rn_fn_106(rn_e_10, rn_e_11));
}
else if ((_Bool)(rn_v_89)) {
rn_fn_17("while (");
rn_fn_12();
rn_fn_97();
rn_fn_17(") ");
rn_fn_104(((rn_e_12 = rn_v_85), (rn_e_13 = INT64_C(1)), rn_i64_add(rn_e_12, rn_e_13)));
}
else if ((_Bool)(rn_v_91)) {
rn_fn_103(rn_v_86);
}
else if ((_Bool)((rn_v_92 || rn_v_93))) {
if ((_Bool)((((rn_e_14 = rn_v_45), (rn_e_15 = INT64_C(0)), rn_e_14 == rn_e_15) || ((((rn_e_16 = rn_v_83), (rn_e_17 = INT64_C(0)), rn_e_16 != rn_e_17) && ((rn_e_18 = rn_v_45), (rn_e_19 = rn_v_84), rn_e_18 <= rn_e_19)))))) {
((rn_e_20 = INT64_C(9)), (rn_e_21 = rn_v_86), rn_fn_1(rn_e_20, rn_e_21));
return;
}
rn_fn_99(rn_array_get(rn_v_80, ((rn_e_22 = rn_v_45), (rn_e_23 = INT64_C(1)), rn_i64_sub(rn_e_22, rn_e_23))));
rn_fn_18();
rn_fn_12();
rn_fn_16(INT64_C(59));
rn_fn_17(";\n");
}
else if ((_Bool)(rn_v_94)) {
rn_fn_105(rn_v_86);
}
else if ((_Bool)(((rn_e_24 = rn_v_0.r_field_3), (rn_e_25 = INT64_C(256)), rn_e_24 == rn_e_25))) {
rn_fn_96();
}
else if ((_Bool)(((rn_e_26 = rn_v_0.r_field_3), (rn_e_27 = INT64_C(123)), rn_e_26 == rn_e_27))) {
rn_fn_109(((rn_e_28 = rn_v_85), (rn_e_29 = INT64_C(1)), rn_i64_add(rn_e_28, rn_e_29)));
}
else {
rn_fn_2(INT64_C(2));
}
}
static void rn_fn_109(int64_t rn_v_85) {
int64_t rn_e_0;
int64_t rn_e_1;
int64_t rn_e_2;
int64_t rn_e_3;
int64_t rn_e_4;
int64_t rn_e_5;
int64_t rn_e_6;
int64_t rn_e_7;
int64_t rn_e_8;
int64_t rn_e_9;
int64_t rn_e_10;
int64_t rn_e_11;
int64_t rn_e_12;
int64_t rn_e_13;
int64_t rn_e_14;
int64_t rn_e_15;
int64_t rn_e_16;
int64_t rn_e_17;
int64_t rn_e_18;
int64_t rn_e_19;
int64_t rn_e_20;
int64_t rn_e_21;
int64_t rn_e_22;
int64_t rn_e_23;
int64_t rn_e_24;
int64_t rn_e_25;
int64_t rn_e_26;
int64_t rn_e_27;
int64_t rn_e_28;
int64_t rn_e_29;
if ((_Bool)(((rn_e_0 = rn_v_85), (rn_e_1 = INT64_C(64)), rn_e_0 > rn_e_1))) {
rn_fn_2(INT64_C(3));
return;
}
int64_t rn_v_86 = rn_v_44;
int64_t rn_v_87 = rn_v_82;
int64_t rn_v_88 = rn_v_81;
rn_v_44 = rn_v_25;
rn_fn_16(INT64_C(123));
rn_fn_17("{\n");
int64_t rn_v_89 = rn_v_16;
if ((_Bool)(((rn_e_2 = rn_v_85), (rn_e_3 = INT64_C(1)), rn_e_2 == rn_e_3))) {
int64_t rn_v_90 = INT64_C(0);
rn_v_90 = rn_v_21;
while ((_Bool)((((rn_e_4 = rn_v_90), (rn_e_5 = rn_v_25), rn_e_4 < rn_e_5) && ((rn_e_6 = rn_v_17), (rn_e_7 = INT64_C(0)), rn_e_6 == rn_e_7)))) {
if ((_Bool)(((rn_e_12 = rn_array_get(rn_v_22, ((rn_e_10 = ((rn_e_8 = rn_v_90), (rn_e_9 = INT64_C(5)), rn_i64_mul(rn_e_8, rn_e_9))), (rn_e_11 = INT64_C(2)), rn_i64_add(rn_e_10, rn_e_11)))), (rn_e_13 = INT64_C(4)), rn_e_12 == rn_e_13))) {
rn_fn_17("rn_refs_4(&");
rn_fn_30(rn_v_90);
rn_fn_17(", 1);\n");
((rn_e_14 = rn_v_90), (rn_e_15 = INT64_C(4)), rn_fn_71(rn_e_14, rn_e_15));
}
rn_v_90 = ((rn_e_16 = rn_v_90), (rn_e_17 = INT64_C(1)), rn_i64_add(rn_e_16, rn_e_17));
}
}
while ((_Bool)((((rn_e_18 = rn_v_17), (rn_e_19 = INT64_C(0)), rn_e_18 == rn_e_19) && ((rn_e_20 = rn_v_0.r_field_3), (rn_e_21 = INT64_C(125)), rn_e_20 != rn_e_21)))) {
rn_fn_108(rn_v_85);
}
if ((_Bool)((((rn_e_22 = rn_v_85), (rn_e_23 = INT64_C(1)), rn_e_22 == rn_e_23) && ((rn_e_24 = rn_v_46), (rn_e_25 = INT64_C(0)), rn_e_24 != rn_e_25)))) {
if ((_Bool)((!rn_v_47))) {
rn_fn_2(INT64_C(9));
}
rn_fn_17("rn_missing_return(\"bootstrap function\");\nreturn ");
if ((_Bool)(rn_fn_54(rn_v_46))) {
rn_fn_57(rn_v_46);
}
else if ((_Bool)(rn_fn_34(rn_v_46))) {
rn_fn_17("(");
rn_fn_48(rn_v_46);
rn_fn_17("){0}");
}
else {
rn_fn_17("0");
}
rn_fn_17(";\n");
}
else {
rn_fn_99(rn_v_87);
}
if ((_Bool)(((rn_e_26 = rn_v_85), (rn_e_27 = INT64_C(1)), rn_e_26 == rn_e_27))) {
rn_fn_89(rn_v_89);
((rn_e_28 = rn_v_89), (rn_e_29 = INT64_C(0)), rn_fn_44(rn_e_28, rn_e_29));
}
rn_v_82 = rn_v_87;
rn_v_81 = rn_v_88;
rn_v_25 = rn_v_44;
rn_v_44 = rn_v_86;
rn_fn_16(INT64_C(125));
rn_fn_17("}\n");
}
static void rn_fn_110(int64_t rn_v_85) {
int64_t rn_e_0;
int64_t rn_e_1;
int64_t rn_e_2;
int64_t rn_e_3;
int64_t rn_e_4;
int64_t rn_e_5;
int64_t rn_e_6;
int64_t rn_e_7;
if ((_Bool)(((rn_e_0 = rn_v_85), (rn_e_1 = INT64_C(64)), rn_e_0 > rn_e_1))) {
rn_fn_2(INT64_C(3));
return;
}
rn_fn_12();
rn_fn_17("if (");
rn_fn_97();
rn_fn_17(") ");
rn_fn_109(((rn_e_2 = rn_v_85), (rn_e_3 = INT64_C(1)), rn_i64_add(rn_e_2, rn_e_3)));
int64_t rn_v_86 = rn_fn_14("else");
if ((_Bool)(rn_v_86)) {
rn_fn_12();
rn_fn_17("else ");
int64_t rn_v_87 = rn_fn_14("if");
if ((_Bool)(rn_v_87)) {
rn_fn_110(((rn_e_4 = rn_v_85), (rn_e_5 = INT64_C(1)), rn_i64_add(rn_e_4, rn_e_5)));
}
else {
rn_fn_109(((rn_e_6 = rn_v_85), (rn_e_7 = INT64_C(1)), rn_i64_add(rn_e_6, rn_e_7)));
}
}
}
static int64_t rn_fn_111(void) {
int64_t rn_e_0;
int64_t rn_e_1;
int64_t rn_e_2;
int64_t rn_e_3;
int64_t rn_e_4;
int64_t rn_e_5;
int64_t rn_e_6;
int64_t rn_e_7;
int64_t rn_e_8;
int64_t rn_e_9;
int64_t rn_v_85 = rn_fn_14("i64");
int64_t rn_v_86 = rn_fn_14("int");
int64_t rn_v_87 = rn_fn_14("f64");
int64_t rn_v_88 = rn_fn_14("bool");
int64_t rn_v_89 = rn_fn_14("str");
int64_t rn_v_90 = rn_fn_14("frozen");
if ((_Bool)(rn_v_90)) {
rn_fn_12();
rn_fn_16(INT64_C(91));
if ((_Bool)((!rn_fn_14("i64")))) {
rn_fn_2(INT64_C(2));
}
rn_fn_12();
rn_fn_16(INT64_C(93));
return INT64_C(7);
}
if ((_Bool)((rn_v_85 || rn_v_86))) {
rn_fn_12();
return INT64_C(1);
}
if ((_Bool)(rn_v_88)) {
rn_fn_12();
return INT64_C(2);
}
if ((_Bool)(rn_v_89)) {
rn_fn_12();
return INT64_C(3);
}
if ((_Bool)(rn_v_87)) {
rn_fn_12();
return INT64_C(6);
}
if ((_Bool)(((rn_e_0 = rn_v_0.r_field_3), (rn_e_1 = INT64_C(256)), rn_e_0 == rn_e_1))) {
int64_t rn_v_91 = ((rn_e_2 = rn_v_0.r_field_2), (rn_e_3 = rn_v_0.r_field_1), rn_fn_46(rn_e_2, rn_e_3));
if ((_Bool)(((rn_e_4 = rn_v_91), (rn_e_5 = INT64_C(0)), rn_e_4 == rn_e_5))) {
rn_v_91 = ((rn_e_6 = rn_v_0.r_field_2), (rn_e_7 = rn_v_0.r_field_1), rn_fn_52(rn_e_6, rn_e_7));
}
if ((_Bool)(((rn_e_8 = rn_v_91), (rn_e_9 = INT64_C(0)), rn_e_8 == rn_e_9))) {
rn_fn_2(INT64_C(6));
}
rn_fn_12();
return rn_v_91;
}
rn_fn_16(INT64_C(91));
int64_t rn_v_91 = rn_fn_14("i64");
if ((_Bool)((!rn_v_91))) {
rn_fn_2(INT64_C(2));
}
rn_fn_12();
rn_fn_16(INT64_C(93));
return INT64_C(4);
rn_missing_return("bootstrap function");
return 0;
}
static void rn_fn_112(int64_t rn_v_85, int64_t rn_v_86) {
int64_t rn_e_0;
int64_t rn_e_1;
int64_t rn_e_2;
int64_t rn_e_3;
int64_t rn_e_4;
int64_t rn_e_5;
int64_t rn_e_6;
int64_t rn_e_7;
int64_t rn_e_8;
int64_t rn_e_9;
int64_t rn_e_10;
int64_t rn_e_11;
int64_t rn_e_12;
int64_t rn_e_13;
int64_t rn_e_14;
int64_t rn_e_15;
int64_t rn_e_16;
int64_t rn_e_17;
int64_t rn_e_18;
int64_t rn_e_19;
int64_t rn_e_20;
int64_t rn_e_21;
int64_t rn_e_22;
int64_t rn_e_23;
int64_t rn_e_24;
int64_t rn_e_25;
int64_t rn_e_26;
int64_t rn_e_27;
int64_t rn_e_28;
int64_t rn_e_29;
int64_t rn_e_30;
int64_t rn_e_31;
int64_t rn_e_32;
int64_t rn_e_33;
int64_t rn_e_34;
int64_t rn_e_35;
int64_t rn_e_36;
int64_t rn_e_37;
int64_t rn_e_38;
int64_t rn_e_39;
int64_t rn_e_40;
int64_t rn_e_41;
int64_t rn_e_42;
int64_t rn_e_43;
int64_t rn_e_44;
int64_t rn_e_45;
int64_t rn_e_46;
int64_t rn_e_47;
int64_t rn_e_48;
int64_t rn_e_49;
int64_t rn_e_50;
int64_t rn_e_51;
int64_t rn_e_52;
int64_t rn_e_53;
int64_t rn_e_54;
int64_t rn_e_55;
int64_t rn_e_56;
int64_t rn_e_57;
int64_t rn_e_58;
int64_t rn_e_59;
int64_t rn_e_60;
int64_t rn_e_61;
int64_t rn_e_62;
int64_t rn_e_63;
int64_t rn_e_64;
int64_t rn_e_65;
int64_t rn_e_66;
int64_t rn_e_67;
int64_t rn_e_68;
int64_t rn_e_69;
int64_t rn_e_70;
int64_t rn_e_71;
int64_t rn_e_72;
int64_t rn_e_73;
int64_t rn_e_74;
int64_t rn_e_75;
int64_t rn_e_76;
int64_t rn_e_77;
int64_t rn_e_78;
int64_t rn_e_79;
int64_t rn_e_80;
int64_t rn_e_81;
int64_t rn_e_82;
int64_t rn_e_83;
int64_t rn_e_84;
int64_t rn_e_85;
int64_t rn_e_86;
int64_t rn_e_87;
int64_t rn_e_88;
int64_t rn_e_89;
int64_t rn_e_90;
int64_t rn_e_91;
int64_t rn_e_92;
int64_t rn_e_93;
int64_t rn_e_94;
int64_t rn_e_95;
int64_t rn_e_96;
int64_t rn_e_97;
int64_t rn_e_98;
int64_t rn_e_99;
int64_t rn_e_100;
int64_t rn_e_101;
int64_t rn_e_102;
int64_t rn_e_103;
int64_t rn_e_104;
int64_t rn_e_105;
int64_t rn_e_106;
int64_t rn_e_107;
int64_t rn_e_108;
int64_t rn_e_109;
int64_t rn_e_110;
int64_t rn_e_111;
int64_t rn_e_112;
int64_t rn_e_113;
int64_t rn_e_114;
int64_t rn_e_115;
int64_t rn_e_116;
int64_t rn_e_117;
int64_t rn_e_118;
int64_t rn_e_119;
int64_t rn_e_120;
int64_t rn_e_121;
int64_t rn_e_122;
int64_t rn_e_123;
int64_t rn_e_124;
int64_t rn_e_125;
int64_t rn_e_126;
int64_t rn_e_127;
int64_t rn_e_128;
int64_t rn_e_129;
int64_t rn_e_130;
const char *rn_e_131;
int64_t rn_e_132;
int64_t rn_e_133;
int64_t rn_e_134;
int64_t rn_e_135;
int64_t rn_e_136;
int64_t rn_e_137;
int64_t rn_e_138;
int64_t rn_e_139;
int64_t rn_e_140;
int64_t rn_e_141;
int64_t rn_e_142;
int64_t rn_e_143;
int64_t rn_e_144;
int64_t rn_e_145;
int64_t rn_e_146;
int64_t rn_e_147;
int64_t rn_e_148;
int64_t rn_e_149;
int64_t rn_e_150;
int64_t rn_e_151;
int64_t rn_e_152;
int64_t rn_e_153;
int64_t rn_e_154;
int64_t rn_e_155;
rn_fn_12();
if ((_Bool)(((rn_e_0 = rn_v_0.r_field_3), (rn_e_1 = INT64_C(256)), rn_e_0 != rn_e_1))) {
rn_fn_2(INT64_C(2));
return;
}
int64_t rn_v_87 = rn_v_0.r_field_2;
int64_t rn_v_88 = INT64_C(0);
int64_t rn_v_89 = rn_v_0.r_field_2;
int64_t rn_v_90 = rn_v_0.r_field_1;
rn_fn_12();
if ((_Bool)(((rn_e_2 = rn_v_0.r_field_3), (rn_e_3 = INT64_C(266)), rn_e_2 == rn_e_3))) {
int64_t rn_v_91 = ((rn_e_4 = rn_v_89), (rn_e_5 = rn_v_90), rn_fn_46(rn_e_4, rn_e_5));
if ((_Bool)((((!rn_fn_125(rn_v_12)) || (!rn_fn_34(rn_v_91))) || rn_v_86))) {
((rn_e_6 = INT64_C(17)), (rn_e_7 = rn_v_87), rn_fn_1(rn_e_6, rn_e_7));
return;
}
rn_v_88 = rn_v_91;
rn_fn_12();
}
else {
rn_v_0.r_field_1 = rn_v_89;
rn_fn_12();
}
if ((_Bool)(((rn_e_8 = rn_v_0.r_field_3), (rn_e_9 = INT64_C(256)), rn_e_8 != rn_e_9))) {
rn_fn_2(INT64_C(2));
return;
}
int64_t rn_v_91 = (((rn_e_10 = rn_v_88), (rn_e_11 = INT64_C(0)), rn_e_10 == rn_e_11) && rn_fn_14("main"));
int64_t rn_v_92 = (((rn_e_12 = rn_v_88), (rn_e_13 = INT64_C(0)), rn_e_12 == rn_e_13) && rn_fn_14("print"));
int64_t rn_v_93 = INT64_C(0);
if ((_Bool)(((rn_e_14 = rn_v_88), (rn_e_15 = INT64_C(0)), rn_e_14 == rn_e_15))) {
rn_v_93 = rn_fn_36();
}
int64_t rn_v_94 = rn_v_0.r_field_2;
int64_t rn_v_95 = rn_v_0.r_field_1;
int64_t rn_v_96 = ((rn_e_16 = rn_v_88), (rn_e_17 = rn_v_94), (rn_e_18 = rn_v_95), rn_fn_33(rn_e_16, rn_e_17, rn_e_18));
if ((_Bool)(((rn_e_19 = rn_v_17), (rn_e_20 = INT64_C(0)), rn_e_19 != rn_e_20))) {
return;
}
int64_t rn_v_97 = (((rn_e_21 = rn_v_88), (rn_e_22 = INT64_C(0)), rn_e_21 == rn_e_22) && rn_fn_14("unsafe"));
if ((_Bool)((((rn_v_92 || rn_v_97) || ((rn_e_23 = rn_v_93), (rn_e_24 = INT64_C(0)), rn_e_23 != rn_e_24)) || ((rn_v_85 && ((rn_e_25 = rn_v_96), (rn_e_26 = INT64_C(0)), rn_e_25 != rn_e_26)))))) {
rn_fn_2(INT64_C(6));
return;
}
if ((_Bool)((rn_v_86 && rn_v_91))) {
rn_fn_2(INT64_C(15));
return;
}
if ((_Bool)(rn_v_86)) {
rn_fn_17("#ifdef RN_AMBER_STAGE\n");
}
else if ((_Bool)(((rn_e_27 = rn_v_31), (rn_e_28 = INT64_C(0)), rn_e_27 != rn_e_28))) {
rn_fn_17("#ifndef RN_AMBER_STAGE\n");
}
int64_t rn_v_98 = INT64_C(0);
rn_v_98 = rn_v_96;
if ((_Bool)(rn_v_85)) {
if ((_Bool)(((rn_e_29 = rn_v_26), (rn_e_30 = INT64_C(2048)), rn_e_29 >= rn_e_30))) {
rn_fn_2(INT64_C(3));
return;
}
rn_v_26 = ((rn_e_31 = rn_v_26), (rn_e_32 = INT64_C(1)), rn_i64_add(rn_e_31, rn_e_32));
rn_v_98 = rn_v_26;
if ((_Bool)(rn_v_86)) {
rn_v_33 = ((rn_e_33 = rn_v_33), (rn_e_34 = INT64_C(1)), rn_i64_add(rn_e_33, rn_e_34));
if ((_Bool)(((rn_e_35 = rn_v_33), (rn_e_36 = INT64_C(32)), rn_e_35 > rn_e_36))) {
rn_fn_2(INT64_C(3));
return;
}
rn_array_set(rn_v_29, rn_v_98, INT64_C(1));
}
rn_array_set(rn_v_28, rn_v_98, rn_v_88);
rn_array_set(rn_v_23, ((rn_e_37 = rn_v_98), (rn_e_38 = INT64_C(5)), rn_i64_mul(rn_e_37, rn_e_38)), rn_v_94);
rn_array_set(rn_v_23, ((rn_e_41 = ((rn_e_39 = rn_v_98), (rn_e_40 = INT64_C(5)), rn_i64_mul(rn_e_39, rn_e_40))), (rn_e_42 = INT64_C(1)), rn_i64_add(rn_e_41, rn_e_42)), rn_v_95);
rn_array_set(rn_v_23, ((rn_e_45 = ((rn_e_43 = rn_v_98), (rn_e_44 = INT64_C(5)), rn_i64_mul(rn_e_43, rn_e_44))), (rn_e_46 = INT64_C(3)), rn_i64_add(rn_e_45, rn_e_46)), rn_v_43);
}
int64_t rn_v_99 = rn_v_25;
rn_v_44 = rn_v_99;
int64_t rn_v_100 = rn_v_16;
if ((_Bool)(((rn_e_47 = rn_v_0.r_field_3), (rn_e_48 = INT64_C(256)), rn_e_47 != rn_e_48))) {
rn_fn_2(INT64_C(2));
return;
}
rn_fn_24(rn_v_98);
rn_fn_16(INT64_C(40));
rn_fn_17("(");
if ((_Bool)(rn_v_91)) {
if ((_Bool)(((rn_e_49 = rn_v_12), (rn_e_50 = INT64_C(0)), rn_e_49 != rn_e_50))) {
((rn_e_51 = INT64_C(9)), (rn_e_52 = rn_v_87), rn_fn_1(rn_e_51, rn_e_52));
}
if ((_Bool)(((rn_e_53 = rn_v_0.r_field_3), (rn_e_54 = INT64_C(41)), rn_e_53 != rn_e_54))) {
rn_fn_2(INT64_C(2));
}
if ((_Bool)(rn_v_85)) {
rn_v_19 = rn_v_98;
}
}
int64_t rn_v_101 = INT64_C(0);
if ((_Bool)(((rn_e_55 = rn_v_0.r_field_3), (rn_e_56 = INT64_C(41)), rn_e_55 == rn_e_56))) {
rn_fn_17("void");
}
else {
while ((_Bool)(((rn_e_57 = rn_v_17), (rn_e_58 = INT64_C(0)), rn_e_57 == rn_e_58))) {
int64_t rn_v_102 = rn_v_0.r_field_2;
int64_t rn_v_103 = rn_v_0.r_field_1;
int64_t rn_v_104 = rn_fn_14("true");
int64_t rn_v_105 = rn_fn_14("false");
if ((_Bool)((rn_v_104 || rn_v_105))) {
rn_fn_2(INT64_C(6));
break;
}
rn_fn_16(INT64_C(256));
rn_fn_16(INT64_C(58));
int64_t rn_v_106 = rn_fn_111();
if ((_Bool)(((rn_e_59 = rn_v_17), (rn_e_60 = INT64_C(0)), rn_e_59 != rn_e_60))) {
break;
}
if ((_Bool)(((((rn_v_86 && ((rn_e_61 = rn_v_106), (rn_e_62 = INT64_C(1)), rn_e_61 != rn_e_62)) && ((rn_e_63 = rn_v_106), (rn_e_64 = INT64_C(2)), rn_e_63 != rn_e_64)) && ((rn_e_65 = rn_v_106), (rn_e_66 = INT64_C(4)), rn_e_65 != rn_e_66)) && ((rn_e_67 = rn_v_106), (rn_e_68 = INT64_C(7)), rn_e_67 != rn_e_68)))) {
((rn_e_69 = INT64_C(15)), (rn_e_70 = rn_v_102), rn_fn_1(rn_e_69, rn_e_70));
break;
}
if ((_Bool)(((((((rn_e_71 = rn_v_106), (rn_e_72 = INT64_C(16)), rn_e_71 > rn_e_72) && ((rn_e_73 = rn_v_106), (rn_e_74 = INT64_C(1024)), rn_e_73 < rn_e_74)) && (!rn_fn_34(rn_v_106)))) || ((((rn_e_75 = rn_v_106), (rn_e_76 = INT64_C(1024)), rn_e_75 > rn_e_76) && ((rn_e_77 = rn_array_get(rn_v_67, rn_v_106)), (rn_e_78 = INT64_C(0)), rn_e_77 != rn_e_78)))))) {
((rn_e_79 = INT64_C(7)), (rn_e_80 = rn_v_102), rn_fn_1(rn_e_79, rn_e_80));
break;
}
if ((_Bool)(rn_v_85)) {
if ((_Bool)((((rn_e_81 = rn_v_43), (rn_e_82 = INT64_C(8192)), rn_e_81 >= rn_e_82) || ((rn_e_85 = ((rn_e_83 = rn_v_99), (rn_e_84 = rn_v_101), rn_i64_add(rn_e_83, rn_e_84))), (rn_e_86 = INT64_C(2048)), rn_e_85 >= rn_e_86)))) {
rn_fn_2(INT64_C(3));
break;
}
rn_array_set(rn_v_24, rn_v_43, rn_v_106);
rn_v_43 = ((rn_e_87 = rn_v_43), (rn_e_88 = INT64_C(1)), rn_i64_add(rn_e_87, rn_e_88));
}
else {
int64_t rn_v_107 = ((rn_e_89 = rn_v_102), (rn_e_90 = rn_v_103), (rn_e_91 = rn_v_106), (rn_e_92 = ((rn_e_94 = rn_v_106), (rn_e_95 = INT64_C(4)), rn_e_94 == rn_e_95)), (rn_e_93 = 0), rn_fn_28(rn_e_89, rn_e_90, rn_e_91, rn_e_92, rn_e_93));
if ((_Bool)(((rn_e_96 = rn_v_107), (rn_e_97 = ((rn_e_98 = rn_v_99), (rn_e_99 = rn_v_101), rn_i64_add(rn_e_98, rn_e_99))), rn_e_96 != rn_e_97))) {
((rn_e_100 = INT64_C(6)), (rn_e_101 = rn_v_102), rn_fn_1(rn_e_100, rn_e_101));
}
}
((rn_e_102 = rn_v_16), (rn_e_103 = rn_v_106), rn_fn_74(rn_e_102, rn_e_103));
rn_fn_30(((rn_e_104 = rn_v_99), (rn_e_105 = rn_v_101), rn_i64_add(rn_e_104, rn_e_105)));
rn_v_101 = ((rn_e_106 = rn_v_101), (rn_e_107 = INT64_C(1)), rn_i64_add(rn_e_106, rn_e_107));
int64_t rn_v_107 = rn_fn_15(INT64_C(44));
if ((_Bool)((!rn_v_107))) {
break;
}
rn_fn_17(", ");
}
}
rn_fn_16(INT64_C(41));
rn_fn_17(")");
int64_t rn_v_102 = rn_fn_15(INT64_C(259));
int64_t rn_v_103 = INT64_C(0);
if ((_Bool)(rn_v_102)) {
if ((_Bool)(rn_v_91)) {
rn_fn_2(INT64_C(2));
}
rn_v_103 = rn_fn_111();
if ((_Bool)(((rn_v_86 && ((rn_e_108 = rn_v_103), (rn_e_109 = INT64_C(1)), rn_e_108 != rn_e_109)) && ((rn_e_110 = rn_v_103), (rn_e_111 = INT64_C(2)), rn_e_110 != rn_e_111)))) {
((rn_e_112 = INT64_C(15)), (rn_e_113 = rn_v_87), rn_fn_1(rn_e_112, rn_e_113));
}
if ((_Bool)((((((rn_e_114 = rn_v_103), (rn_e_115 = INT64_C(4)), rn_e_114 == rn_e_115) || ((rn_e_116 = rn_v_103), (rn_e_117 = INT64_C(7)), rn_e_116 == rn_e_117)) || (((((rn_e_118 = rn_v_103), (rn_e_119 = INT64_C(16)), rn_e_118 > rn_e_119) && ((rn_e_120 = rn_v_103), (rn_e_121 = INT64_C(1024)), rn_e_120 < rn_e_121)) && (!rn_fn_34(rn_v_103))))) || ((((rn_e_122 = rn_v_103), (rn_e_123 = INT64_C(1024)), rn_e_122 > rn_e_123) && ((rn_e_124 = rn_array_get(rn_v_67, rn_v_103)), (rn_e_125 = INT64_C(0)), rn_e_124 != rn_e_125)))))) {
((rn_e_126 = INT64_C(7)), (rn_e_127 = rn_v_87), rn_fn_1(rn_e_126, rn_e_127));
}
}
((rn_e_128 = rn_v_100), (rn_e_129 = rn_v_103), rn_fn_74(rn_e_128, rn_e_129));
((rn_e_130 = rn_v_100), (rn_e_131 = "static "), rn_fn_21(rn_e_130, rn_e_131));
if ((_Bool)(rn_v_85)) {
rn_array_set(rn_v_23, ((rn_e_134 = ((rn_e_132 = rn_v_98), (rn_e_133 = INT64_C(5)), rn_i64_mul(rn_e_132, rn_e_133))), (rn_e_135 = INT64_C(2)), rn_i64_add(rn_e_134, rn_e_135)), rn_v_103);
rn_array_set(rn_v_23, ((rn_e_138 = ((rn_e_136 = rn_v_98), (rn_e_137 = INT64_C(5)), rn_i64_mul(rn_e_136, rn_e_137))), (rn_e_139 = INT64_C(4)), rn_i64_add(rn_e_138, rn_e_139)), rn_v_101);
rn_fn_17(";\n");
rn_fn_16(INT64_C(123));
int64_t rn_v_104 = INT64_C(0);
rn_v_104 = INT64_C(1);
while ((_Bool)((((rn_e_140 = rn_v_17), (rn_e_141 = INT64_C(0)), rn_e_140 == rn_e_141) && ((rn_e_142 = rn_v_104), (rn_e_143 = INT64_C(0)), rn_e_142 != rn_e_143)))) {
if ((_Bool)(((rn_e_144 = rn_v_0.r_field_3), (rn_e_145 = INT64_C(0)), rn_e_144 == rn_e_145))) {
rn_fn_2(INT64_C(2));
}
else {
if ((_Bool)(((rn_e_146 = rn_v_0.r_field_3), (rn_e_147 = INT64_C(123)), rn_e_146 == rn_e_147))) {
rn_v_104 = ((rn_e_148 = rn_v_104), (rn_e_149 = INT64_C(1)), rn_i64_add(rn_e_148, rn_e_149));
}
if ((_Bool)(((rn_e_150 = rn_v_0.r_field_3), (rn_e_151 = INT64_C(125)), rn_e_150 == rn_e_151))) {
rn_v_104 = ((rn_e_152 = rn_v_104), (rn_e_153 = INT64_C(1)), rn_i64_sub(rn_e_152, rn_e_153));
}
rn_fn_12();
}
}
}
else {
rn_v_46 = rn_v_103;
rn_v_20 = rn_v_91;
rn_v_47 = 0;
rn_v_72 = INT64_C(0);
rn_v_73 = INT64_C(0);
rn_v_77 = INT64_C(0);
rn_v_38 = 1;
if ((_Bool)(rn_v_86)) {
rn_v_34 = rn_v_98;
}
rn_fn_17(" ");
rn_fn_109(INT64_C(1));
rn_v_34 = INT64_C(0);
rn_v_38 = 0;
rn_v_25 = rn_v_99;
}
rn_v_44 = INT64_C(0);
if ((_Bool)((rn_v_86 || ((rn_e_154 = rn_v_31), (rn_e_155 = INT64_C(0)), rn_e_154 != rn_e_155)))) {
rn_fn_17("#endif /* RN_AMBER_STAGE */\n");
}
}
static void rn_fn_113(int64_t rn_v_85) {
int64_t rn_e_0;
int64_t rn_e_1;
if ((_Bool)(((rn_e_0 = rn_v_85), (rn_e_1 = INT64_C(3)), rn_e_0 == rn_e_1))) {
rn_fn_17("const char *");
}
else {
rn_fn_17("int64_t ");
}
}
static void rn_fn_114(int64_t rn_v_85, int64_t rn_v_86, int64_t rn_v_87) {
int64_t rn_e_0;
int64_t rn_e_1;
int64_t rn_e_2;
int64_t rn_e_3;
int64_t rn_e_4;
int64_t rn_e_5;
int64_t rn_e_6;
int64_t rn_e_7;
int64_t rn_e_8;
int64_t rn_e_9;
int64_t rn_e_10;
int64_t rn_e_11;
if ((_Bool)(((rn_e_0 = rn_v_86), (rn_e_1 = INT64_C(0)), rn_e_0 == rn_e_1))) {
rn_fn_17("void");
}
int64_t rn_v_88 = INT64_C(0);
while ((_Bool)((((rn_e_2 = rn_v_88), (rn_e_3 = rn_v_86), rn_e_2 < rn_e_3) && ((rn_e_4 = rn_v_17), (rn_e_5 = INT64_C(0)), rn_e_4 == rn_e_5)))) {
if ((_Bool)(((rn_e_6 = rn_v_88), (rn_e_7 = INT64_C(0)), rn_e_6 != rn_e_7))) {
rn_fn_17(", ");
}
rn_fn_113(rn_array_get(rn_v_24, ((rn_e_8 = rn_v_85), (rn_e_9 = rn_v_88), rn_i64_add(rn_e_8, rn_e_9))));
if ((_Bool)(rn_v_87)) {
rn_fn_17("rn_arg_");
rn_fn_29(rn_v_88);
}
rn_v_88 = ((rn_e_10 = rn_v_88), (rn_e_11 = INT64_C(1)), rn_i64_add(rn_e_10, rn_e_11));
}
}
static void rn_fn_115(int64_t rn_v_85, int64_t rn_v_86) {
int64_t rn_e_0;
int64_t rn_e_1;
rn_fn_17("\"");
((rn_e_0 = rn_v_85), (rn_e_1 = rn_v_86), rn_fn_19(rn_e_0, rn_e_1));
rn_fn_17("\"");
}
static void rn_fn_116(int64_t rn_v_85, int64_t rn_v_86, int64_t rn_v_87) {
int64_t rn_e_0;
int64_t rn_e_1;
int64_t rn_e_2;
int64_t rn_e_3;
int64_t rn_e_4;
int64_t rn_e_5;
int64_t rn_e_6;
int64_t rn_e_7;
int64_t rn_e_8;
int64_t rn_e_9;
int64_t rn_e_10;
int64_t rn_e_11;
int64_t rn_e_12;
int64_t rn_e_13;
int64_t rn_e_14;
int64_t rn_e_15;
int64_t rn_e_16;
int64_t rn_e_17;
int64_t rn_e_18;
int64_t rn_e_19;
int64_t rn_e_20;
int64_t rn_e_21;
int64_t rn_e_22;
int64_t rn_e_23;
int64_t rn_e_24;
int64_t rn_e_25;
int64_t rn_e_26;
int64_t rn_e_27;
int64_t rn_e_28;
int64_t rn_e_29;
int64_t rn_e_30;
int64_t rn_e_31;
int64_t rn_e_32;
int64_t rn_v_88 = ((rn_e_0 = rn_v_85), (rn_e_1 = INT64_C(5)), rn_i64_mul(rn_e_0, rn_e_1));
int64_t rn_v_89 = rn_array_get(rn_v_23, rn_v_88);
int64_t rn_v_90 = rn_array_get(rn_v_23, ((rn_e_2 = rn_v_88), (rn_e_3 = INT64_C(1)), rn_i64_add(rn_e_2, rn_e_3)));
int64_t rn_v_91 = rn_array_get(rn_v_23, ((rn_e_4 = rn_v_88), (rn_e_5 = INT64_C(3)), rn_i64_add(rn_e_4, rn_e_5)));
int64_t rn_v_92 = rn_array_get(rn_v_23, ((rn_e_6 = rn_v_88), (rn_e_7 = INT64_C(4)), rn_i64_add(rn_e_6, rn_e_7)));
rn_fn_17("_Static_assert(sizeof(void *) == 8, \"Ran FFI requires a 64-bit C ABI\");\n");
if ((_Bool)(((rn_e_8 = rn_v_86), (rn_e_9 = INT64_C(0)), rn_e_8 < rn_e_9))) {
rn_fn_17("extern int64_t rn_fn_");
rn_fn_29(rn_v_85);
rn_fn_17("(");
((rn_e_10 = rn_v_91), (rn_e_11 = rn_v_92), (rn_e_12 = 0), rn_fn_114(rn_e_10, rn_e_11, rn_e_12));
rn_fn_17(") __asm__(RN_FFI_LABEL(");
((rn_e_13 = rn_v_89), (rn_e_14 = rn_v_90), rn_fn_115(rn_e_13, rn_e_14));
rn_fn_17("));\n");
return;
}
rn_fn_17("static int64_t rn_fn_");
rn_fn_29(rn_v_85);
rn_fn_17("(");
((rn_e_15 = rn_v_91), (rn_e_16 = rn_v_92), (rn_e_17 = 1), rn_fn_114(rn_e_15, rn_e_16, rn_e_17));
rn_fn_17(") {\n");
rn_fn_17("const char *rn_library = ");
((rn_e_18 = rn_v_86), (rn_e_19 = rn_v_87), rn_fn_23(rn_e_18, rn_e_19));
rn_fn_17(";\n");
rn_fn_17("const char *rn_symbol = ");
((rn_e_20 = rn_v_89), (rn_e_21 = rn_v_90), rn_fn_115(rn_e_20, rn_e_21));
rn_fn_17(";\n");
rn_fn_17("void *rn_address = rn_ffi_resolve(rn_library, rn_symbol);\n");
rn_fn_17("if (!rn_address) rn_ffi_missing(rn_library, rn_symbol);\n");
rn_fn_17("typedef int64_t (*rn_native_fn)(");
((rn_e_22 = rn_v_91), (rn_e_23 = rn_v_92), (rn_e_24 = 0), rn_fn_114(rn_e_22, rn_e_23, rn_e_24));
rn_fn_17(");\n");
rn_fn_17("_Static_assert(sizeof(rn_native_fn) == sizeof(rn_address), \"C function/data pointer size mismatch\");\n");
rn_fn_17("rn_native_fn rn_native;\nmemcpy(&rn_native, &rn_address, sizeof(rn_native));\nreturn rn_native(");
int64_t rn_v_93 = INT64_C(0);
while ((_Bool)((((rn_e_25 = rn_v_93), (rn_e_26 = rn_v_92), rn_e_25 < rn_e_26) && ((rn_e_27 = rn_v_17), (rn_e_28 = INT64_C(0)), rn_e_27 == rn_e_28)))) {
if ((_Bool)(((rn_e_29 = rn_v_93), (rn_e_30 = INT64_C(0)), rn_e_29 != rn_e_30))) {
rn_fn_17(", ");
}
rn_fn_17("rn_arg_");
rn_fn_29(rn_v_93);
rn_v_93 = ((rn_e_31 = rn_v_93), (rn_e_32 = INT64_C(1)), rn_i64_add(rn_e_31, rn_e_32));
}
rn_fn_17(");\n}\n");
}
static void rn_fn_117(int64_t rn_v_85, int64_t rn_v_86) {
int64_t rn_e_0;
int64_t rn_e_1;
int64_t rn_e_2;
int64_t rn_e_3;
int64_t rn_e_4;
int64_t rn_e_5;
int64_t rn_e_6;
int64_t rn_e_7;
int64_t rn_e_8;
int64_t rn_e_9;
int64_t rn_e_10;
int64_t rn_e_11;
int64_t rn_e_12;
int64_t rn_e_13;
int64_t rn_e_14;
int64_t rn_e_15;
int64_t rn_e_16;
int64_t rn_e_17;
int64_t rn_e_18;
int64_t rn_e_19;
int64_t rn_e_20;
int64_t rn_e_21;
int64_t rn_e_22;
int64_t rn_e_23;
int64_t rn_e_24;
int64_t rn_e_25;
int64_t rn_e_26;
int64_t rn_e_27;
int64_t rn_e_28;
int64_t rn_e_29;
int64_t rn_e_30;
int64_t rn_e_31;
int64_t rn_e_32;
int64_t rn_e_33;
int64_t rn_e_34;
int64_t rn_e_35;
int64_t rn_e_36;
int64_t rn_e_37;
int64_t rn_e_38;
int64_t rn_e_39;
int64_t rn_e_40;
int64_t rn_e_41;
int64_t rn_e_42;
int64_t rn_e_43;
int64_t rn_e_44;
int64_t rn_e_45;
int64_t rn_e_46;
int64_t rn_e_47;
int64_t rn_e_48;
int64_t rn_v_87 = rn_fn_14("fn");
if ((_Bool)((!rn_v_87))) {
rn_fn_2(INT64_C(2));
return;
}
rn_fn_12();
int64_t rn_v_88 = rn_v_0.r_field_2;
int64_t rn_v_89 = rn_v_0.r_field_1;
if ((_Bool)(((rn_e_0 = rn_v_0.r_field_3), (rn_e_1 = INT64_C(256)), rn_e_0 != rn_e_1))) {
rn_fn_2(INT64_C(2));
return;
}
int64_t rn_v_90 = rn_fn_36();
int64_t rn_v_91 = rn_fn_14("main");
int64_t rn_v_92 = rn_fn_14("print");
int64_t rn_v_93 = rn_fn_14("unsafe");
int64_t rn_v_94 = ((rn_e_2 = rn_v_88), (rn_e_3 = rn_v_89), rn_fn_32(rn_e_2, rn_e_3));
if ((_Bool)(((((((rn_e_4 = rn_v_90), (rn_e_5 = INT64_C(0)), rn_e_4 != rn_e_5) || rn_v_91) || rn_v_92) || rn_v_93) || ((rn_e_6 = rn_v_94), (rn_e_7 = INT64_C(0)), rn_e_6 != rn_e_7)))) {
rn_fn_2(INT64_C(6));
return;
}
int64_t rn_v_95 = INT64_C(0);
rn_v_95 = rn_v_88;
while ((_Bool)(((rn_e_8 = rn_v_95), (rn_e_9 = rn_v_89), rn_e_8 < rn_e_9))) {
if ((_Bool)(((rn_e_10 = rn_array_get(rn_v_1, rn_v_95)), (rn_e_11 = INT64_C(128)), rn_e_10 >= rn_e_11))) {
((rn_e_12 = INT64_C(13)), (rn_e_13 = rn_v_88), rn_fn_1(rn_e_12, rn_e_13));
return;
}
rn_v_95 = ((rn_e_14 = rn_v_95), (rn_e_15 = INT64_C(1)), rn_i64_add(rn_e_14, rn_e_15));
}
if ((_Bool)(((rn_e_16 = rn_v_26), (rn_e_17 = INT64_C(2048)), rn_e_16 >= rn_e_17))) {
rn_fn_2(INT64_C(3));
return;
}
rn_fn_12();
rn_fn_16(INT64_C(40));
int64_t rn_v_96 = rn_v_43;
while ((_Bool)((((rn_e_18 = rn_v_17), (rn_e_19 = INT64_C(0)), rn_e_18 == rn_e_19) && ((rn_e_20 = rn_v_0.r_field_3), (rn_e_21 = INT64_C(41)), rn_e_20 != rn_e_21)))) {
if ((_Bool)(((rn_e_24 = ((rn_e_22 = rn_v_43), (rn_e_23 = rn_v_96), rn_i64_sub(rn_e_22, rn_e_23))), (rn_e_25 = INT64_C(6)), rn_e_24 >= rn_e_25))) {
rn_fn_2(INT64_C(9));
return;
}
if ((_Bool)(((rn_e_26 = rn_v_43), (rn_e_27 = INT64_C(8192)), rn_e_26 >= rn_e_27))) {
rn_fn_2(INT64_C(3));
return;
}
rn_fn_16(INT64_C(256));
rn_fn_16(INT64_C(58));
int64_t rn_v_97 = rn_fn_14("i64");
int64_t rn_v_98 = INT64_C(1);
if ((_Bool)(rn_v_97)) {
rn_fn_12();
}
else {
int64_t rn_v_99 = rn_fn_15(INT64_C(42));
int64_t rn_v_100 = rn_fn_14("const");
if ((_Bool)(((!rn_v_99) || (!rn_v_100)))) {
rn_fn_2(INT64_C(7));
return;
}
rn_fn_12();
int64_t rn_v_101 = rn_fn_14("u8");
if ((_Bool)((!rn_v_101))) {
rn_fn_2(INT64_C(7));
return;
}
rn_fn_12();
rn_v_98 = INT64_C(3);
}
rn_array_set(rn_v_24, rn_v_43, rn_v_98);
rn_v_43 = ((rn_e_28 = rn_v_43), (rn_e_29 = INT64_C(1)), rn_i64_add(rn_e_28, rn_e_29));
int64_t rn_v_99 = rn_fn_15(INT64_C(44));
if ((_Bool)((!rn_v_99))) {
break;
}
}
rn_fn_16(INT64_C(41));
rn_fn_16(INT64_C(259));
int64_t rn_v_97 = rn_fn_14("i64");
if ((_Bool)((!rn_v_97))) {
rn_fn_2(INT64_C(7));
return;
}
rn_fn_12();
rn_fn_16(INT64_C(59));
if ((_Bool)(((rn_e_30 = rn_v_17), (rn_e_31 = INT64_C(0)), rn_e_30 != rn_e_31))) {
return;
}
rn_v_26 = ((rn_e_32 = rn_v_26), (rn_e_33 = INT64_C(1)), rn_i64_add(rn_e_32, rn_e_33));
int64_t rn_v_98 = ((rn_e_34 = rn_v_26), (rn_e_35 = INT64_C(5)), rn_i64_mul(rn_e_34, rn_e_35));
rn_array_set(rn_v_23, rn_v_98, rn_v_88);
rn_array_set(rn_v_23, ((rn_e_36 = rn_v_98), (rn_e_37 = INT64_C(1)), rn_i64_add(rn_e_36, rn_e_37)), rn_v_89);
rn_array_set(rn_v_23, ((rn_e_38 = rn_v_98), (rn_e_39 = INT64_C(2)), rn_i64_add(rn_e_38, rn_e_39)), INT64_C(1));
rn_array_set(rn_v_23, ((rn_e_40 = rn_v_98), (rn_e_41 = INT64_C(3)), rn_i64_add(rn_e_40, rn_e_41)), rn_v_96);
rn_array_set(rn_v_23, ((rn_e_42 = rn_v_98), (rn_e_43 = INT64_C(4)), rn_i64_add(rn_e_42, rn_e_43)), ((rn_e_44 = rn_v_43), (rn_e_45 = rn_v_96), rn_i64_sub(rn_e_44, rn_e_45)));
rn_array_set(rn_v_27, rn_v_26, INT64_C(1));
((rn_e_46 = rn_v_26), (rn_e_47 = rn_v_85), (rn_e_48 = rn_v_86), rn_fn_116(rn_e_46, rn_e_47, rn_e_48));
}
static void rn_fn_118(int64_t rn_v_85) {
int64_t rn_e_0;
int64_t rn_e_1;
int64_t rn_e_2;
int64_t rn_e_3;
int64_t rn_e_4;
int64_t rn_e_5;
int64_t rn_e_6;
int64_t rn_e_7;
int64_t rn_e_8;
int64_t rn_e_9;
int64_t rn_e_10;
int64_t rn_e_11;
int64_t rn_e_12;
int64_t rn_e_13;
int64_t rn_e_14;
int64_t rn_e_15;
int64_t rn_e_16;
int64_t rn_e_17;
rn_fn_12();
int64_t rn_v_86 = rn_fn_14("extern");
if ((_Bool)((!rn_v_86))) {
rn_fn_2(INT64_C(2));
return;
}
rn_fn_12();
int64_t rn_v_87 = rn_fn_13("\"C\"");
if ((_Bool)((((rn_e_0 = rn_v_0.r_field_3), (rn_e_1 = INT64_C(258)), rn_e_0 != rn_e_1) || (!rn_v_87)))) {
rn_fn_2(INT64_C(13));
return;
}
rn_fn_12();
int64_t rn_v_88 = rn_i64_neg(INT64_C(1));
int64_t rn_v_89 = INT64_C(0);
int64_t rn_v_90 = rn_fn_14("from");
if ((_Bool)(rn_v_90)) {
rn_fn_12();
if ((_Bool)((((rn_e_2 = rn_v_0.r_field_3), (rn_e_3 = INT64_C(258)), rn_e_2 != rn_e_3) || ((rn_e_6 = ((rn_e_4 = rn_v_0.r_field_1), (rn_e_5 = rn_v_0.r_field_2), rn_i64_sub(rn_e_4, rn_e_5))), (rn_e_7 = INT64_C(2)), rn_e_6 <= rn_e_7)))) {
rn_fn_2(INT64_C(13));
return;
}
rn_v_88 = rn_v_0.r_field_2;
rn_v_89 = rn_v_0.r_field_1;
rn_fn_12();
}
rn_fn_16(INT64_C(123));
while ((_Bool)((((rn_e_8 = rn_v_17), (rn_e_9 = INT64_C(0)), rn_e_8 == rn_e_9) && ((rn_e_10 = rn_v_0.r_field_3), (rn_e_11 = INT64_C(125)), rn_e_10 != rn_e_11)))) {
if ((_Bool)((((rn_e_12 = rn_v_85), (rn_e_13 = INT64_C(2)), rn_e_12 == rn_e_13) && ((rn_e_14 = rn_v_0.r_field_3), (rn_e_15 = INT64_C(0)), rn_e_14 != rn_e_15)))) {
rn_fn_12();
}
else {
((rn_e_16 = rn_v_88), (rn_e_17 = rn_v_89), rn_fn_117(rn_e_16, rn_e_17));
}
}
rn_fn_16(INT64_C(125));
}
static void rn_fn_119(int64_t rn_v_85) {
int64_t rn_e_0;
int64_t rn_e_1;
int64_t rn_e_2;
int64_t rn_e_3;
int64_t rn_e_4;
int64_t rn_e_5;
int64_t rn_e_6;
int64_t rn_e_7;
int64_t rn_e_8;
int64_t rn_e_9;
int64_t rn_e_10;
int64_t rn_e_11;
int64_t rn_e_12;
int64_t rn_e_13;
int64_t rn_e_14;
int64_t rn_e_15;
int64_t rn_e_16;
int64_t rn_e_17;
int64_t rn_e_18;
int64_t rn_e_19;
int64_t rn_e_20;
int64_t rn_e_21;
int64_t rn_e_22;
int64_t rn_e_23;
int64_t rn_e_24;
int64_t rn_e_25;
int64_t rn_e_26;
int64_t rn_e_27;
int64_t rn_e_28;
int64_t rn_e_29;
int64_t rn_e_30;
int64_t rn_e_31;
int64_t rn_e_32;
int64_t rn_e_33;
int64_t rn_e_34;
int64_t rn_e_35;
int64_t rn_e_36;
int64_t rn_e_37;
int64_t rn_e_38;
int64_t rn_e_39;
int64_t rn_e_40;
int64_t rn_e_41;
int64_t rn_e_42;
int64_t rn_e_43;
int64_t rn_e_44;
int64_t rn_e_45;
int64_t rn_e_46;
int64_t rn_e_47;
int64_t rn_e_48;
int64_t rn_e_49;
int64_t rn_e_50;
int64_t rn_e_51;
int64_t rn_e_52;
int64_t rn_e_53;
int64_t rn_e_54;
int64_t rn_v_86 = rn_v_0.r_field_2;
rn_fn_12();
int64_t rn_v_87 = rn_v_0.r_field_2;
int64_t rn_v_88 = rn_v_0.r_field_1;
int64_t rn_v_89 = (rn_fn_14("true") || rn_fn_14("false"));
if ((_Bool)(rn_v_89)) {
rn_fn_2(INT64_C(6));
return;
}
rn_fn_16(INT64_C(256));
rn_fn_16(INT64_C(58));
int64_t rn_v_90 = rn_fn_111();
if ((_Bool)(((rn_e_0 = rn_v_90), (rn_e_1 = INT64_C(7)), rn_e_0 != rn_e_1))) {
((rn_e_2 = INT64_C(15)), (rn_e_3 = rn_v_86), rn_fn_1(rn_e_2, rn_e_3));
return;
}
rn_fn_16(INT64_C(61));
int64_t rn_v_91 = rn_v_0.r_field_2;
int64_t rn_v_92 = rn_v_0.r_field_1;
rn_fn_16(INT64_C(256));
rn_fn_16(INT64_C(40));
int64_t rn_v_93 = INT64_C(0);
if ((_Bool)(((rn_e_4 = rn_v_0.r_field_3), (rn_e_5 = INT64_C(257)), rn_e_4 != rn_e_5))) {
rn_fn_2(INT64_C(15));
return;
}
int64_t rn_v_94 = rn_v_0.r_field_2;
while ((_Bool)((((rn_e_6 = rn_v_94), (rn_e_7 = rn_v_0.r_field_1), rn_e_6 < rn_e_7) && ((rn_e_8 = rn_v_93), (rn_e_9 = INT64_C(16384)), rn_e_8 <= rn_e_9)))) {
rn_v_93 = ((rn_e_14 = ((rn_e_12 = ((rn_e_10 = rn_v_93), (rn_e_11 = INT64_C(10)), rn_i64_mul(rn_e_10, rn_e_11))), (rn_e_13 = rn_fn_3(rn_v_94)), rn_i64_add(rn_e_12, rn_e_13))), (rn_e_15 = INT64_C(48)), rn_i64_sub(rn_e_14, rn_e_15));
rn_v_94 = ((rn_e_16 = rn_v_94), (rn_e_17 = INT64_C(1)), rn_i64_add(rn_e_16, rn_e_17));
}
rn_fn_12();
rn_fn_16(INT64_C(41));
int64_t rn_v_95 = rn_i64_neg(INT64_C(1));
int64_t rn_v_96 = INT64_C(0);
if ((_Bool)(rn_fn_14("fuse"))) {
rn_fn_12();
rn_v_95 = rn_v_0.r_field_2;
rn_v_96 = rn_v_0.r_field_1;
rn_fn_16(INT64_C(256));
}
rn_fn_16(INT64_C(59));
if ((_Bool)((((rn_e_18 = rn_v_17), (rn_e_19 = INT64_C(0)), rn_e_18 != rn_e_19) || ((rn_e_20 = rn_v_85), (rn_e_21 = INT64_C(2)), rn_e_20 == rn_e_21)))) {
return;
}
if ((_Bool)(((((rn_e_22 = rn_v_31), (rn_e_23 = INT64_C(32)), rn_e_22 >= rn_e_23) || ((rn_e_24 = rn_v_93), (rn_e_25 = INT64_C(1)), rn_e_24 < rn_e_25)) || ((rn_e_26 = rn_v_93), (rn_e_27 = ((rn_e_28 = INT64_C(16384)), (rn_e_29 = rn_v_32), rn_i64_sub(rn_e_28, rn_e_29))), rn_e_26 > rn_e_27)))) {
((rn_e_30 = INT64_C(15)), (rn_e_31 = rn_v_86), rn_fn_1(rn_e_30, rn_e_31));
return;
}
int64_t rn_v_97 = ((rn_e_32 = rn_v_87), (rn_e_33 = rn_v_88), (rn_e_34 = INT64_C(7)), (rn_e_35 = 0), (rn_e_36 = 0), rn_fn_28(rn_e_32, rn_e_33, rn_e_34, rn_e_35, rn_e_36));
int64_t rn_v_98 = ((rn_e_37 = rn_v_31), (rn_e_38 = INT64_C(9)), rn_i64_mul(rn_e_37, rn_e_38));
rn_array_set(rn_v_30, rn_v_98, rn_v_97);
rn_array_set(rn_v_30, ((rn_e_39 = rn_v_98), (rn_e_40 = INT64_C(1)), rn_i64_add(rn_e_39, rn_e_40)), rn_v_91);
rn_array_set(rn_v_30, ((rn_e_41 = rn_v_98), (rn_e_42 = INT64_C(2)), rn_i64_add(rn_e_41, rn_e_42)), rn_v_92);
rn_array_set(rn_v_30, ((rn_e_43 = rn_v_98), (rn_e_44 = INT64_C(3)), rn_i64_add(rn_e_43, rn_e_44)), rn_v_93);
rn_array_set(rn_v_30, ((rn_e_45 = rn_v_98), (rn_e_46 = INT64_C(4)), rn_i64_add(rn_e_45, rn_e_46)), rn_v_12);
rn_array_set(rn_v_30, ((rn_e_47 = rn_v_98), (rn_e_48 = INT64_C(6)), rn_i64_add(rn_e_47, rn_e_48)), rn_v_95);
rn_array_set(rn_v_30, ((rn_e_49 = rn_v_98), (rn_e_50 = INT64_C(7)), rn_i64_add(rn_e_49, rn_e_50)), rn_v_96);
rn_v_31 = ((rn_e_51 = rn_v_31), (rn_e_52 = INT64_C(1)), rn_i64_add(rn_e_51, rn_e_52));
rn_v_32 = ((rn_e_53 = rn_v_32), (rn_e_54 = rn_v_93), rn_i64_add(rn_e_53, rn_e_54));
rn_fn_17("#ifndef RN_AMBER_STAGE\nstatic const rn_frozen_i64 ");
rn_fn_30(rn_v_97);
rn_fn_17(";\n#endif /* RN_AMBER_STAGE */\n");
}
static void rn_fn_120(int64_t rn_v_85) {
int64_t rn_e_0;
int64_t rn_e_1;
int64_t rn_e_2;
int64_t rn_e_3;
int64_t rn_e_4;
int64_t rn_e_5;
int64_t rn_e_6;
int64_t rn_e_7;
while ((_Bool)(((rn_e_0 = rn_v_17), (rn_e_1 = INT64_C(0)), rn_e_0 == rn_e_1))) {
int64_t rn_v_86 = rn_fn_14("import");
int64_t rn_v_87 = rn_fn_14("struct");
int64_t rn_v_88 = rn_fn_14("enum");
int64_t rn_v_89 = rn_fn_14("let");
int64_t rn_v_90 = rn_fn_14("unsafe");
if ((_Bool)(rn_v_86)) {
rn_fn_12();
int64_t rn_v_91 = rn_fn_13("\"fs\"");
int64_t rn_v_92 = rn_fn_13("\"text\"");
int64_t rn_v_93 = rn_fn_13("\"math\"");
int64_t rn_v_94 = rn_fn_13("\"time\"");
int64_t rn_v_95 = rn_fn_13("\"process\"");
if ((_Bool)((((rn_e_2 = rn_v_0.r_field_3), (rn_e_3 = INT64_C(258)), rn_e_2 != rn_e_3) || ((((((!rn_v_91) && (!rn_v_92)) && (!rn_v_93)) && (!rn_v_94)) && (!rn_v_95)))))) {
rn_fn_2(INT64_C(5));
}
if ((_Bool)(rn_v_91)) {
rn_v_49 = 1;
}
if ((_Bool)(rn_v_92)) {
rn_v_48 = 1;
}
if ((_Bool)(rn_v_93)) {
rn_v_50 = 1;
}
if ((_Bool)(rn_v_94)) {
rn_v_51 = 1;
}
if ((_Bool)(rn_v_95)) {
rn_v_52 = 1;
}
rn_fn_16(INT64_C(258));
rn_fn_16(INT64_C(59));
}
else if ((_Bool)(rn_v_90)) {
rn_fn_118(rn_v_85);
}
else if ((_Bool)(rn_v_87)) {
((rn_e_4 = rn_v_85), (rn_e_5 = 0), rn_fn_73(rn_e_4, rn_e_5));
}
else if ((_Bool)(rn_fn_14("class"))) {
if ((_Bool)((!rn_fn_125(rn_v_12)))) {
rn_fn_2(INT64_C(17));
}
else {
((rn_e_6 = rn_v_85), (rn_e_7 = 1), rn_fn_73(rn_e_6, rn_e_7));
}
}
else if ((_Bool)(rn_v_88)) {
rn_fn_72(rn_v_85);
}
else if ((_Bool)(rn_v_89)) {
rn_fn_95(rn_v_85);
}
else if ((_Bool)(rn_fn_14("amber"))) {
int64_t rn_v_91 = rn_v_0.r_field_2;
rn_fn_12();
int64_t rn_v_92 = rn_fn_14("fn");
rn_v_0.r_field_1 = rn_v_91;
rn_fn_12();
if ((_Bool)(rn_v_92)) {
break;
}
rn_fn_119(rn_v_85);
}
else {
break;
}
}
}
static void rn_fn_121(int64_t rn_v_85) {
int64_t rn_e_0;
int64_t rn_e_1;
int64_t rn_e_2;
int64_t rn_e_3;
int64_t rn_e_4;
int64_t rn_e_5;
while ((_Bool)((((rn_e_0 = rn_v_17), (rn_e_1 = INT64_C(0)), rn_e_0 == rn_e_1) && ((rn_e_2 = rn_v_0.r_field_3), (rn_e_3 = INT64_C(0)), rn_e_2 != rn_e_3)))) {
int64_t rn_v_86 = rn_fn_14("amber");
if ((_Bool)(rn_v_86)) {
rn_fn_12();
}
int64_t rn_v_87 = rn_fn_14("fn");
if ((_Bool)((!rn_v_87))) {
rn_fn_2(INT64_C(2));
}
else {
((rn_e_4 = rn_v_85), (rn_e_5 = rn_v_86), rn_fn_112(rn_e_4, rn_e_5));
}
}
}
static void rn_fn_122(int64_t rn_v_85, int64_t rn_v_86) {
int64_t rn_e_0;
int64_t rn_e_1;
int64_t rn_e_2;
int64_t rn_e_3;
rn_v_12 = rn_v_85;
rn_v_0.r_field_0 = rn_array_get(rn_v_2, ((rn_e_2 = ((rn_e_0 = rn_v_85), (rn_e_1 = INT64_C(6)), rn_i64_mul(rn_e_0, rn_e_1))), (rn_e_3 = INT64_C(1)), rn_i64_add(rn_e_2, rn_e_3)));
rn_v_0.r_field_1 = rn_v_86;
rn_fn_12();
}
static int64_t rn_fn_123(int64_t rn_v_85, int64_t rn_v_86) {
int64_t rn_e_0;
int64_t rn_e_1;
int64_t rn_e_2;
int64_t rn_e_3;
rn_i64_array *rn_e_4;
int64_t rn_e_5;
const char *rn_e_6;
int64_t rn_e_7;
int64_t rn_e_8;
int64_t rn_e_9;
int64_t rn_e_10;
int64_t rn_e_11;
int64_t rn_e_12;
int64_t rn_e_13;
int64_t rn_e_14;
if ((_Bool)(((rn_e_2 = ((rn_e_0 = rn_v_86), (rn_e_1 = rn_v_85), rn_i64_sub(rn_e_0, rn_e_1))), (rn_e_3 = INT64_C(8)), rn_e_2 < rn_e_3))) {
return 0;
}
int64_t rn_v_87 = ((rn_e_4 = rn_v_15), (rn_e_5 = INT64_C(0)), (rn_e_6 = "include/"), r_text_copy_bytes(rn_e_4, rn_e_5, rn_e_6));
int64_t rn_v_88 = INT64_C(0);
while ((_Bool)(((rn_e_7 = rn_v_88), (rn_e_8 = rn_v_87), rn_e_7 < rn_e_8))) {
if ((_Bool)(((rn_e_11 = rn_array_get(rn_v_1, ((rn_e_9 = rn_v_85), (rn_e_10 = rn_v_88), rn_i64_add(rn_e_9, rn_e_10)))), (rn_e_12 = rn_array_get(rn_v_15, rn_v_88)), rn_e_11 != rn_e_12))) {
return 0;
}
rn_v_88 = ((rn_e_13 = rn_v_88), (rn_e_14 = INT64_C(1)), rn_i64_add(rn_e_13, rn_e_14));
}
return 1;
rn_missing_return("bootstrap function");
return 0;
}
static int64_t rn_fn_124(rn_i64_array *rn_v_85, int64_t rn_v_86, int64_t rn_v_87) {
int64_t rn_e_0;
int64_t rn_e_1;
int64_t rn_e_2;
int64_t rn_e_3;
int64_t rn_e_4;
int64_t rn_e_5;
int64_t rn_e_6;
int64_t rn_e_7;
int64_t rn_e_8;
int64_t rn_e_9;
int64_t rn_e_10;
int64_t rn_e_11;
int64_t rn_e_12;
int64_t rn_e_13;
int64_t rn_e_14;
int64_t rn_e_15;
int64_t rn_e_16;
int64_t rn_e_17;
int64_t rn_e_18;
int64_t rn_e_19;
rn_refs_4(&rn_v_85, 1);
{
int64_t rn_return = ((((((rn_e_2 = ((rn_e_0 = rn_v_87), (rn_e_1 = rn_v_86), rn_i64_sub(rn_e_0, rn_e_1))), (rn_e_3 = INT64_C(5)), rn_e_2 >= rn_e_3) && ((rn_e_6 = rn_array_get(rn_v_85, ((rn_e_4 = rn_v_87), (rn_e_5 = INT64_C(4)), rn_i64_sub(rn_e_4, rn_e_5)))), (rn_e_7 = INT64_C(46)), rn_e_6 == rn_e_7)) && ((rn_e_10 = rn_array_get(rn_v_85, ((rn_e_8 = rn_v_87), (rn_e_9 = INT64_C(3)), rn_i64_sub(rn_e_8, rn_e_9)))), (rn_e_11 = INT64_C(114)), rn_e_10 == rn_e_11)) && ((rn_e_14 = rn_array_get(rn_v_85, ((rn_e_12 = rn_v_87), (rn_e_13 = INT64_C(2)), rn_i64_sub(rn_e_12, rn_e_13)))), (rn_e_15 = INT64_C(110)), rn_e_14 == rn_e_15)) && ((rn_e_18 = rn_array_get(rn_v_85, ((rn_e_16 = rn_v_87), (rn_e_17 = INT64_C(1)), rn_i64_sub(rn_e_16, rn_e_17)))), (rn_e_19 = INT64_C(99)), rn_e_18 == rn_e_19));
rn_refs_4(&rn_v_85, 0);
return rn_return;
}
rn_missing_return("bootstrap function");
return 0;
}
static int64_t rn_fn_125(int64_t rn_v_85) {
int64_t rn_e_0;
int64_t rn_e_1;
rn_i64_array *rn_e_2;
int64_t rn_e_3;
int64_t rn_e_4;
int64_t rn_e_5;
int64_t rn_e_6;
int64_t rn_e_7;
int64_t rn_e_8;
int64_t rn_e_9;
int64_t rn_e_10;
int64_t rn_v_86 = ((rn_e_0 = rn_v_85), (rn_e_1 = INT64_C(240)), rn_i64_mul(rn_e_0, rn_e_1));
return ((rn_e_2 = rn_v_4), (rn_e_3 = rn_v_86), (rn_e_4 = ((rn_e_5 = rn_v_86), (rn_e_6 = rn_array_get(rn_v_2, ((rn_e_9 = ((rn_e_7 = rn_v_85), (rn_e_8 = INT64_C(6)), rn_i64_mul(rn_e_7, rn_e_8))), (rn_e_10 = INT64_C(4)), rn_i64_add(rn_e_9, rn_e_10)))), rn_i64_add(rn_e_5, rn_e_6))), rn_fn_124(rn_e_2, rn_e_3, rn_e_4));
rn_missing_return("bootstrap function");
return 0;
}
static int64_t rn_fn_126(int64_t rn_v_85, int64_t rn_v_86, int64_t rn_v_87) {
rn_i64_array *rn_e_0;
int64_t rn_e_1;
int64_t rn_e_2;
int64_t rn_e_3;
int64_t rn_e_4;
int64_t rn_e_5;
int64_t rn_e_6;
int64_t rn_e_7;
int64_t rn_e_8;
int64_t rn_e_9;
int64_t rn_e_10;
int64_t rn_e_11;
int64_t rn_e_12;
int64_t rn_e_13;
int64_t rn_e_14;
int64_t rn_e_15;
int64_t rn_e_16;
int64_t rn_e_17;
int64_t rn_e_18;
int64_t rn_e_19;
int64_t rn_e_20;
int64_t rn_e_21;
int64_t rn_e_22;
int64_t rn_e_23;
int64_t rn_e_24;
int64_t rn_e_25;
int64_t rn_e_26;
int64_t rn_e_27;
int64_t rn_e_28;
int64_t rn_e_29;
int64_t rn_e_30;
int64_t rn_e_31;
int64_t rn_e_32;
int64_t rn_e_33;
int64_t rn_e_34;
int64_t rn_e_35;
int64_t rn_e_36;
int64_t rn_e_37;
int64_t rn_e_38;
int64_t rn_e_39;
int64_t rn_e_40;
int64_t rn_e_41;
int64_t rn_e_42;
int64_t rn_e_43;
int64_t rn_e_44;
int64_t rn_e_45;
int64_t rn_e_46;
int64_t rn_e_47;
int64_t rn_e_48;
int64_t rn_e_49;
int64_t rn_e_50;
int64_t rn_e_51;
int64_t rn_e_52;
int64_t rn_e_53;
int64_t rn_e_54;
int64_t rn_e_55;
int64_t rn_e_56;
int64_t rn_e_57;
int64_t rn_e_58;
int64_t rn_e_59;
int64_t rn_e_60;
int64_t rn_e_61;
int64_t rn_e_62;
int64_t rn_e_63;
int64_t rn_e_64;
if ((_Bool)((!((rn_e_0 = rn_v_1), (rn_e_1 = rn_v_86), (rn_e_2 = rn_v_87), rn_fn_124(rn_e_0, rn_e_1, rn_e_2))))) {
if ((_Bool)(((((rn_e_5 = ((rn_e_3 = rn_v_87), (rn_e_4 = rn_v_86), rn_i64_sub(rn_e_3, rn_e_4))), (rn_e_6 = INT64_C(4)), rn_e_5 < rn_e_6) || ((rn_e_9 = rn_array_get(rn_v_1, ((rn_e_7 = rn_v_87), (rn_e_8 = INT64_C(3)), rn_i64_sub(rn_e_7, rn_e_8)))), (rn_e_10 = INT64_C(46)), rn_e_9 != rn_e_10)) || ((rn_e_13 = rn_array_get(rn_v_1, ((rn_e_11 = rn_v_87), (rn_e_12 = INT64_C(2)), rn_i64_sub(rn_e_11, rn_e_12)))), (rn_e_14 = INT64_C(114)), rn_e_13 != rn_e_14)))) {
return INT64_C(0);
}
if ((_Bool)((((rn_e_17 = rn_array_get(rn_v_1, ((rn_e_15 = rn_v_87), (rn_e_16 = INT64_C(1)), rn_i64_sub(rn_e_15, rn_e_16)))), (rn_e_18 = INT64_C(104)), rn_e_17 != rn_e_18) && ((rn_e_21 = rn_array_get(rn_v_1, ((rn_e_19 = rn_v_87), (rn_e_20 = INT64_C(1)), rn_i64_sub(rn_e_19, rn_e_20)))), (rn_e_22 = INT64_C(110)), rn_e_21 != rn_e_22)))) {
return INT64_C(0);
}
}
int64_t rn_v_88 = ((rn_e_23 = rn_v_85), (rn_e_24 = INT64_C(240)), rn_i64_mul(rn_e_23, rn_e_24));
int64_t rn_v_89 = INT64_C(0);
int64_t rn_v_90 = ((rn_e_25 = rn_v_86), (rn_e_26 = rn_v_87), rn_fn_123(rn_e_25, rn_e_26));
if ((_Bool)((!rn_v_90))) {
int64_t rn_v_91 = INT64_C(0);
while ((_Bool)(((rn_e_27 = rn_v_91), (rn_e_28 = rn_array_get(rn_v_2, ((rn_e_31 = ((rn_e_29 = rn_v_85), (rn_e_30 = INT64_C(6)), rn_i64_mul(rn_e_29, rn_e_30))), (rn_e_32 = INT64_C(4)), rn_i64_add(rn_e_31, rn_e_32)))), rn_e_27 < rn_e_28))) {
if ((_Bool)(((rn_e_35 = rn_array_get(rn_v_4, ((rn_e_33 = rn_v_88), (rn_e_34 = rn_v_91), rn_i64_add(rn_e_33, rn_e_34)))), (rn_e_36 = INT64_C(47)), rn_e_35 == rn_e_36))) {
rn_v_89 = ((rn_e_37 = rn_v_91), (rn_e_38 = INT64_C(1)), rn_i64_add(rn_e_37, rn_e_38));
}
rn_v_91 = ((rn_e_39 = rn_v_91), (rn_e_40 = INT64_C(1)), rn_i64_add(rn_e_39, rn_e_40));
}
}
if ((_Bool)(((rn_e_45 = ((rn_e_43 = ((rn_e_41 = rn_v_89), (rn_e_42 = rn_v_87), rn_i64_add(rn_e_41, rn_e_42))), (rn_e_44 = rn_v_86), rn_i64_sub(rn_e_43, rn_e_44))), (rn_e_46 = INT64_C(240)), rn_e_45 > rn_e_46))) {
return INT64_C(0);
}
int64_t rn_v_91 = INT64_C(0);
while ((_Bool)(((rn_e_47 = rn_v_91), (rn_e_48 = rn_v_89), rn_e_47 < rn_e_48))) {
rn_array_set(rn_v_5, rn_v_91, rn_array_get(rn_v_4, ((rn_e_49 = rn_v_88), (rn_e_50 = rn_v_91), rn_i64_add(rn_e_49, rn_e_50))));
rn_v_91 = ((rn_e_51 = rn_v_91), (rn_e_52 = INT64_C(1)), rn_i64_add(rn_e_51, rn_e_52));
}
while ((_Bool)(((rn_e_57 = ((rn_e_55 = ((rn_e_53 = rn_v_86), (rn_e_54 = rn_v_91), rn_i64_add(rn_e_53, rn_e_54))), (rn_e_56 = rn_v_89), rn_i64_sub(rn_e_55, rn_e_56))), (rn_e_58 = rn_v_87), rn_e_57 < rn_e_58))) {
rn_array_set(rn_v_5, rn_v_91, rn_array_get(rn_v_1, ((rn_e_61 = ((rn_e_59 = rn_v_86), (rn_e_60 = rn_v_91), rn_i64_add(rn_e_59, rn_e_60))), (rn_e_62 = rn_v_89), rn_i64_sub(rn_e_61, rn_e_62))));
rn_v_91 = ((rn_e_63 = rn_v_91), (rn_e_64 = INT64_C(1)), rn_i64_add(rn_e_63, rn_e_64));
}
return rn_v_91;
rn_missing_return("bootstrap function");
return 0;
}
static int64_t rn_fn_127(int64_t rn_v_85) {
int64_t rn_e_0;
int64_t rn_e_1;
int64_t rn_e_2;
int64_t rn_e_3;
int64_t rn_e_4;
int64_t rn_e_5;
int64_t rn_e_6;
int64_t rn_e_7;
int64_t rn_e_8;
int64_t rn_e_9;
int64_t rn_e_10;
int64_t rn_e_11;
int64_t rn_e_12;
int64_t rn_e_13;
int64_t rn_e_14;
int64_t rn_e_15;
int64_t rn_e_16;
int64_t rn_e_17;
int64_t rn_e_18;
int64_t rn_e_19;
int64_t rn_e_20;
int64_t rn_e_21;
int64_t rn_v_86 = INT64_C(0);
while ((_Bool)(((rn_e_0 = rn_v_86), (rn_e_1 = rn_v_10), rn_e_0 < rn_e_1))) {
if ((_Bool)(((rn_e_6 = rn_array_get(rn_v_2, ((rn_e_4 = ((rn_e_2 = rn_v_86), (rn_e_3 = INT64_C(6)), rn_i64_mul(rn_e_2, rn_e_3))), (rn_e_5 = INT64_C(4)), rn_i64_add(rn_e_4, rn_e_5)))), (rn_e_7 = rn_v_85), rn_e_6 == rn_e_7))) {
int64_t rn_v_87 = INT64_C(0);
while ((_Bool)((((rn_e_8 = rn_v_87), (rn_e_9 = rn_v_85), rn_e_8 < rn_e_9) && ((rn_e_14 = rn_array_get(rn_v_4, ((rn_e_12 = ((rn_e_10 = rn_v_86), (rn_e_11 = INT64_C(240)), rn_i64_mul(rn_e_10, rn_e_11))), (rn_e_13 = rn_v_87), rn_i64_add(rn_e_12, rn_e_13)))), (rn_e_15 = rn_array_get(rn_v_5, rn_v_87)), rn_e_14 == rn_e_15)))) {
rn_v_87 = ((rn_e_16 = rn_v_87), (rn_e_17 = INT64_C(1)), rn_i64_add(rn_e_16, rn_e_17));
}
if ((_Bool)(((rn_e_18 = rn_v_87), (rn_e_19 = rn_v_85), rn_e_18 == rn_e_19))) {
return rn_v_86;
}
}
rn_v_86 = ((rn_e_20 = rn_v_86), (rn_e_21 = INT64_C(1)), rn_i64_add(rn_e_20, rn_e_21));
}
return rn_i64_neg(INT64_C(1));
rn_missing_return("bootstrap function");
return 0;
}
static void rn_fn_128(int64_t rn_v_85, int64_t rn_v_86, int64_t rn_v_87) {
int64_t rn_e_0;
int64_t rn_e_1;
int64_t rn_e_2;
int64_t rn_e_3;
int64_t rn_e_4;
int64_t rn_e_5;
int64_t rn_e_6;
int64_t rn_e_7;
int64_t rn_e_8;
int64_t rn_e_9;
int64_t rn_e_10;
int64_t rn_e_11;
int64_t rn_e_12;
int64_t rn_e_13;
int64_t rn_e_14;
int64_t rn_e_15;
int64_t rn_e_16;
int64_t rn_e_17;
int64_t rn_e_18;
int64_t rn_e_19;
rn_i64_array *rn_e_20;
int64_t rn_e_21;
rn_i64_array *rn_e_22;
int64_t rn_e_23;
rn_i64_array *rn_e_24;
int64_t rn_e_25;
rn_i64_array *rn_e_26;
int64_t rn_e_27;
rn_i64_array *rn_e_28;
int64_t rn_e_29;
int64_t rn_e_30;
int64_t rn_e_31;
int64_t rn_e_32;
int64_t rn_e_33;
int64_t rn_e_34;
int64_t rn_e_35;
int64_t rn_e_36;
int64_t rn_e_37;
int64_t rn_e_38;
int64_t rn_e_39;
int64_t rn_e_40;
int64_t rn_e_41;
int64_t rn_e_42;
int64_t rn_e_43;
int64_t rn_e_44;
int64_t rn_e_45;
int64_t rn_e_46;
int64_t rn_e_47;
int64_t rn_e_48;
int64_t rn_e_49;
int64_t rn_e_50;
int64_t rn_e_51;
int64_t rn_e_52;
int64_t rn_e_53;
int64_t rn_e_54;
int64_t rn_e_55;
int64_t rn_e_56;
int64_t rn_e_57;
int64_t rn_e_58;
int64_t rn_e_59;
int64_t rn_e_60;
int64_t rn_e_61;
int64_t rn_e_62;
int64_t rn_e_63;
int64_t rn_e_64;
int64_t rn_e_65;
int64_t rn_e_66;
int64_t rn_e_67;
int64_t rn_e_68;
int64_t rn_e_69;
int64_t rn_e_70;
int64_t rn_e_71;
int64_t rn_e_72;
int64_t rn_e_73;
int64_t rn_e_74;
int64_t rn_e_75;
int64_t rn_e_76;
int64_t rn_e_77;
int64_t rn_e_78;
int64_t rn_e_79;
int64_t rn_e_80;
int64_t rn_e_81;
int64_t rn_e_82;
int64_t rn_e_83;
int64_t rn_e_84;
int64_t rn_e_85;
int64_t rn_e_86;
int64_t rn_e_87;
int64_t rn_e_88;
int64_t rn_e_89;
int64_t rn_e_90;
int64_t rn_e_91;
int64_t rn_v_88 = rn_fn_127(rn_v_85);
if ((_Bool)(((rn_e_0 = rn_v_88), (rn_e_1 = INT64_C(0)), rn_e_0 >= rn_e_1))) {
if ((_Bool)(((rn_e_6 = rn_array_get(rn_v_2, ((rn_e_4 = ((rn_e_2 = rn_v_88), (rn_e_3 = INT64_C(6)), rn_i64_mul(rn_e_2, rn_e_3))), (rn_e_5 = INT64_C(5)), rn_i64_add(rn_e_4, rn_e_5)))), (rn_e_7 = INT64_C(0)), rn_e_6 == rn_e_7))) {
((rn_e_8 = INT64_C(11)), (rn_e_9 = rn_v_86), rn_fn_1(rn_e_8, rn_e_9));
}
return;
}
if ((_Bool)((((rn_e_10 = rn_v_87), (rn_e_11 = INT64_C(16)), rn_e_10 >= rn_e_11) || ((rn_e_12 = rn_v_10), (rn_e_13 = INT64_C(64)), rn_e_12 >= rn_e_13)))) {
((rn_e_14 = INT64_C(3)), (rn_e_15 = rn_v_86), rn_fn_1(rn_e_14, rn_e_15));
return;
}
int64_t rn_v_89 = INT64_C(0);
if ((_Bool)(((rn_e_16 = rn_v_7), (rn_e_17 = INT64_C(0)), rn_e_16 > rn_e_17))) {
int64_t rn_v_90 = INT64_C(0);
if ((_Bool)(((rn_e_18 = rn_v_87), (rn_e_19 = INT64_C(0)), rn_e_18 != rn_e_19))) {
rn_v_90 = rn_v_85;
}
rn_v_89 = ((rn_e_20 = rn_v_6), (rn_e_21 = rn_v_7), (rn_e_22 = rn_v_5), (rn_e_23 = rn_v_90), (rn_e_24 = rn_v_1), (rn_e_25 = rn_v_9), r_read_project_into(rn_e_20, rn_e_21, rn_e_22, rn_e_23, rn_e_24, rn_e_25));
}
else {
rn_v_89 = ((rn_e_26 = rn_v_5), (rn_e_27 = rn_v_85), (rn_e_28 = rn_v_1), (rn_e_29 = rn_v_9), r_read_source_into(rn_e_26, rn_e_27, rn_e_28, rn_e_29));
}
if ((_Bool)(((rn_e_30 = rn_v_89), (rn_e_31 = rn_i64_neg(INT64_C(2))), rn_e_30 == rn_e_31))) {
((rn_e_32 = INT64_C(3)), (rn_e_33 = rn_v_86), rn_fn_1(rn_e_32, rn_e_33));
return;
}
if ((_Bool)(((rn_e_34 = rn_v_89), (rn_e_35 = INT64_C(0)), rn_e_34 < rn_e_35))) {
((rn_e_36 = INT64_C(5)), (rn_e_37 = rn_v_86), rn_fn_1(rn_e_36, rn_e_37));
return;
}
int64_t rn_v_90 = rn_v_10;
rn_v_10 = ((rn_e_38 = rn_v_10), (rn_e_39 = INT64_C(1)), rn_i64_add(rn_e_38, rn_e_39));
int64_t rn_v_91 = ((rn_e_40 = rn_v_90), (rn_e_41 = INT64_C(6)), rn_i64_mul(rn_e_40, rn_e_41));
int64_t rn_v_92 = rn_v_9;
rn_v_9 = ((rn_e_42 = rn_v_9), (rn_e_43 = rn_v_89), rn_i64_add(rn_e_42, rn_e_43));
rn_array_set(rn_v_2, rn_v_91, rn_v_92);
rn_array_set(rn_v_2, ((rn_e_44 = rn_v_91), (rn_e_45 = INT64_C(1)), rn_i64_add(rn_e_44, rn_e_45)), rn_v_9);
rn_array_set(rn_v_2, ((rn_e_46 = rn_v_91), (rn_e_47 = INT64_C(4)), rn_i64_add(rn_e_46, rn_e_47)), rn_v_85);
int64_t rn_v_93 = INT64_C(0);
while ((_Bool)(((rn_e_48 = rn_v_93), (rn_e_49 = rn_v_85), rn_e_48 < rn_e_49))) {
rn_array_set(rn_v_4, ((rn_e_52 = ((rn_e_50 = rn_v_90), (rn_e_51 = INT64_C(240)), rn_i64_mul(rn_e_50, rn_e_51))), (rn_e_53 = rn_v_93), rn_i64_add(rn_e_52, rn_e_53)), rn_array_get(rn_v_5, rn_v_93));
rn_v_93 = ((rn_e_54 = rn_v_93), (rn_e_55 = INT64_C(1)), rn_i64_add(rn_e_54, rn_e_55));
}
((rn_e_56 = rn_v_90), (rn_e_57 = rn_v_92), rn_fn_122(rn_e_56, rn_e_57));
if ((_Bool)((((rn_e_58 = rn_v_90), (rn_e_59 = INT64_C(0)), rn_e_58 == rn_e_59) && rn_fn_125(rn_v_90)))) {
rn_fn_2(INT64_C(17));
return;
}
while ((_Bool)(((rn_e_60 = rn_v_17), (rn_e_61 = INT64_C(0)), rn_e_60 == rn_e_61))) {
int64_t rn_v_94 = rn_fn_14("import");
int64_t rn_v_95 = rn_fn_14("imp");
if ((_Bool)(((!rn_v_94) && (!rn_v_95)))) {
break;
}
rn_fn_12();
if ((_Bool)(((rn_e_62 = rn_v_0.r_field_3), (rn_e_63 = INT64_C(258)), rn_e_62 != rn_e_63))) {
rn_fn_2(INT64_C(5));
break;
}
int64_t rn_v_96 = rn_fn_13("\"fs\"");
int64_t rn_v_97 = rn_fn_13("\"text\"");
int64_t rn_v_98 = rn_fn_13("\"math\"");
int64_t rn_v_99 = rn_fn_13("\"time\"");
int64_t rn_v_100 = rn_fn_13("\"process\"");
int64_t rn_v_101 = rn_v_0.r_field_2;
int64_t rn_v_102 = ((rn_e_64 = rn_v_0.r_field_1), (rn_e_65 = INT64_C(1)), rn_i64_sub(rn_e_64, rn_e_65));
rn_fn_12();
if ((_Bool)(((rn_e_66 = rn_v_0.r_field_3), (rn_e_67 = INT64_C(59)), rn_e_66 != rn_e_67))) {
rn_fn_2(INT64_C(2));
break;
}
int64_t rn_v_103 = rn_v_0.r_field_1;
if ((_Bool)(rn_v_96)) {
rn_v_49 = 1;
}
else if ((_Bool)(rn_v_97)) {
rn_v_48 = 1;
}
else if ((_Bool)(rn_v_98)) {
rn_v_50 = 1;
}
else if ((_Bool)(rn_v_99)) {
rn_v_51 = 1;
}
else if ((_Bool)(rn_v_100)) {
rn_v_52 = 1;
}
else {
int64_t rn_v_104 = ((rn_e_68 = rn_v_90), (rn_e_69 = ((rn_e_71 = rn_v_101), (rn_e_72 = INT64_C(1)), rn_i64_add(rn_e_71, rn_e_72))), (rn_e_70 = rn_v_102), rn_fn_126(rn_e_68, rn_e_69, rn_e_70));
if ((_Bool)(((rn_e_73 = rn_v_104), (rn_e_74 = INT64_C(0)), rn_e_73 == rn_e_74))) {
((rn_e_75 = INT64_C(5)), (rn_e_76 = rn_v_101), rn_fn_1(rn_e_75, rn_e_76));
break;
}
((rn_e_77 = rn_v_104), (rn_e_78 = rn_v_101), (rn_e_79 = ((rn_e_80 = rn_v_87), (rn_e_81 = INT64_C(1)), rn_i64_add(rn_e_80, rn_e_81))), rn_fn_128(rn_e_77, rn_e_78, rn_e_79));
}
if ((_Bool)(((rn_e_82 = rn_v_17), (rn_e_83 = INT64_C(0)), rn_e_82 != rn_e_83))) {
return;
}
((rn_e_84 = rn_v_90), (rn_e_85 = rn_v_103), rn_fn_122(rn_e_84, rn_e_85));
}
rn_array_set(rn_v_2, ((rn_e_86 = rn_v_91), (rn_e_87 = INT64_C(2)), rn_i64_add(rn_e_86, rn_e_87)), rn_v_0.r_field_2);
rn_array_set(rn_v_2, ((rn_e_88 = rn_v_91), (rn_e_89 = INT64_C(5)), rn_i64_add(rn_e_88, rn_e_89)), INT64_C(1));
rn_array_set(rn_v_3, rn_v_11, rn_v_90);
rn_v_11 = ((rn_e_90 = rn_v_11), (rn_e_91 = INT64_C(1)), rn_i64_add(rn_e_90, rn_e_91));
}
static void rn_fn_129(int64_t rn_v_85) {
int64_t rn_e_0;
int64_t rn_e_1;
int64_t rn_e_2;
int64_t rn_e_3;
int64_t rn_e_4;
int64_t rn_e_5;
int64_t rn_e_6;
int64_t rn_e_7;
int64_t rn_e_8;
int64_t rn_e_9;
int64_t rn_e_10;
int64_t rn_e_11;
int64_t rn_e_12;
int64_t rn_e_13;
int64_t rn_e_14;
int64_t rn_e_15;
int64_t rn_e_16;
int64_t rn_e_17;
int64_t rn_v_86 = INT64_C(0);
while ((_Bool)((((rn_e_0 = rn_v_86), (rn_e_1 = rn_v_11), rn_e_0 < rn_e_1) && ((rn_e_2 = rn_v_17), (rn_e_3 = INT64_C(0)), rn_e_2 == rn_e_3)))) {
int64_t rn_v_87 = rn_array_get(rn_v_3, rn_v_86);
int64_t rn_v_88 = rn_array_get(rn_v_2, ((rn_e_6 = ((rn_e_4 = rn_v_87), (rn_e_5 = INT64_C(6)), rn_i64_mul(rn_e_4, rn_e_5))), (rn_e_7 = INT64_C(2)), rn_i64_add(rn_e_6, rn_e_7)));
((rn_e_8 = rn_v_87), (rn_e_9 = rn_v_88), rn_fn_122(rn_e_8, rn_e_9));
rn_fn_120(rn_v_85);
if ((_Bool)(((rn_e_10 = rn_v_85), (rn_e_11 = INT64_C(1)), rn_e_10 == rn_e_11))) {
rn_array_set(rn_v_2, ((rn_e_14 = ((rn_e_12 = rn_v_87), (rn_e_13 = INT64_C(6)), rn_i64_mul(rn_e_12, rn_e_13))), (rn_e_15 = INT64_C(3)), rn_i64_add(rn_e_14, rn_e_15)), rn_v_0.r_field_2);
}
rn_v_86 = ((rn_e_16 = rn_v_86), (rn_e_17 = INT64_C(1)), rn_i64_add(rn_e_16, rn_e_17));
}
}
static void rn_fn_130(int64_t rn_v_85) {
int64_t rn_e_0;
int64_t rn_e_1;
int64_t rn_e_2;
int64_t rn_e_3;
int64_t rn_e_4;
int64_t rn_e_5;
int64_t rn_e_6;
int64_t rn_e_7;
int64_t rn_e_8;
int64_t rn_e_9;
int64_t rn_e_10;
int64_t rn_e_11;
int64_t rn_v_86 = INT64_C(0);
while ((_Bool)((((rn_e_0 = rn_v_86), (rn_e_1 = rn_v_11), rn_e_0 < rn_e_1) && ((rn_e_2 = rn_v_17), (rn_e_3 = INT64_C(0)), rn_e_2 == rn_e_3)))) {
int64_t rn_v_87 = rn_array_get(rn_v_3, rn_v_86);
int64_t rn_v_88 = rn_array_get(rn_v_2, ((rn_e_6 = ((rn_e_4 = rn_v_87), (rn_e_5 = INT64_C(6)), rn_i64_mul(rn_e_4, rn_e_5))), (rn_e_7 = INT64_C(3)), rn_i64_add(rn_e_6, rn_e_7)));
((rn_e_8 = rn_v_87), (rn_e_9 = rn_v_88), rn_fn_122(rn_e_8, rn_e_9));
rn_fn_121(rn_v_85);
rn_v_86 = ((rn_e_10 = rn_v_86), (rn_e_11 = INT64_C(1)), rn_i64_add(rn_e_10, rn_e_11));
}
}
static void rn_fn_131(int64_t rn_v_85) {
int64_t rn_e_0;
int64_t rn_e_1;
int64_t rn_e_2;
int64_t rn_e_3;
const char *rn_e_4;
rn_i64_array *rn_e_5;
int64_t rn_e_6;
int64_t rn_e_7;
int64_t rn_e_8;
int64_t rn_e_9;
int64_t rn_e_10;
int64_t rn_e_11;
int64_t rn_e_12;
rn_i64_array *rn_e_13;
int64_t rn_e_14;
const char *rn_e_15;
const char *rn_e_16;
rn_i64_array *rn_e_17;
int64_t rn_e_18;
int64_t rn_e_19;
int64_t rn_e_20;
int64_t rn_e_21;
int64_t rn_e_22;
int64_t rn_e_23;
int64_t rn_e_24;
int64_t rn_e_25;
int64_t rn_e_26;
int64_t rn_e_27;
int64_t rn_e_28;
int64_t rn_e_29;
int64_t rn_e_30;
int64_t rn_e_31;
int64_t rn_e_32;
const char *rn_e_33;
rn_i64_array *rn_e_34;
int64_t rn_e_35;
int64_t rn_e_36;
int64_t rn_e_37;
if ((_Bool)((((rn_e_0 = rn_v_85), (rn_e_1 = INT64_C(0)), rn_e_0 == rn_e_1) && ((rn_e_2 = rn_v_7), (rn_e_3 = INT64_C(0)), rn_e_2 > rn_e_3)))) {
int64_t rn_v_86 = ((rn_e_4 = "error.path"), (rn_e_5 = rn_v_6), (rn_e_6 = rn_v_7), r_write_bytes(rn_e_4, rn_e_5, rn_e_6));
return;
}
int64_t rn_v_86 = rn_array_get(rn_v_2, ((rn_e_9 = ((rn_e_7 = rn_v_85), (rn_e_8 = INT64_C(6)), rn_i64_mul(rn_e_7, rn_e_8))), (rn_e_10 = INT64_C(4)), rn_i64_add(rn_e_9, rn_e_10)));
if ((_Bool)(((rn_e_11 = rn_v_86), (rn_e_12 = INT64_C(0)), rn_e_11 == rn_e_12))) {
int64_t rn_v_87 = ((rn_e_13 = rn_v_5), (rn_e_14 = INT64_C(0)), (rn_e_15 = "input.rn"), r_text_copy_bytes(rn_e_13, rn_e_14, rn_e_15));
int64_t rn_v_88 = ((rn_e_16 = "error.path"), (rn_e_17 = rn_v_5), (rn_e_18 = rn_v_87), r_write_bytes(rn_e_16, rn_e_17, rn_e_18));
return;
}
int64_t rn_v_87 = INT64_C(0);
while ((_Bool)(((rn_e_19 = rn_v_87), (rn_e_20 = rn_v_8), rn_e_19 < rn_e_20))) {
rn_array_set(rn_v_14, rn_v_87, rn_array_get(rn_v_6, rn_v_87));
rn_v_87 = ((rn_e_21 = rn_v_87), (rn_e_22 = INT64_C(1)), rn_i64_add(rn_e_21, rn_e_22));
}
rn_v_87 = INT64_C(0);
while ((_Bool)(((rn_e_23 = rn_v_87), (rn_e_24 = rn_v_86), rn_e_23 < rn_e_24))) {
rn_array_set(rn_v_14, ((rn_e_25 = rn_v_8), (rn_e_26 = rn_v_87), rn_i64_add(rn_e_25, rn_e_26)), rn_array_get(rn_v_4, ((rn_e_29 = ((rn_e_27 = rn_v_85), (rn_e_28 = INT64_C(240)), rn_i64_mul(rn_e_27, rn_e_28))), (rn_e_30 = rn_v_87), rn_i64_add(rn_e_29, rn_e_30))));
rn_v_87 = ((rn_e_31 = rn_v_87), (rn_e_32 = INT64_C(1)), rn_i64_add(rn_e_31, rn_e_32));
}
int64_t rn_v_88 = ((rn_e_33 = "error.path"), (rn_e_34 = rn_v_14), (rn_e_35 = ((rn_e_36 = rn_v_8), (rn_e_37 = rn_v_86), rn_i64_add(rn_e_36, rn_e_37))), r_write_bytes(rn_e_33, rn_e_34, rn_e_35));
}
static void rn_fn_132(void) {
int64_t rn_e_0;
int64_t rn_e_1;
int64_t rn_e_2;
int64_t rn_e_3;
int64_t rn_e_4;
int64_t rn_e_5;
int64_t rn_e_6;
int64_t rn_e_7;
int64_t rn_e_8;
int64_t rn_e_9;
int64_t rn_e_10;
int64_t rn_e_11;
int64_t rn_e_12;
int64_t rn_e_13;
int64_t rn_e_14;
int64_t rn_e_15;
int64_t rn_e_16;
int64_t rn_e_17;
int64_t rn_e_18;
int64_t rn_e_19;
int64_t rn_e_20;
int64_t rn_e_21;
int64_t rn_e_22;
int64_t rn_e_23;
int64_t rn_e_24;
int64_t rn_e_25;
int64_t rn_e_26;
int64_t rn_e_27;
int64_t rn_e_28;
int64_t rn_e_29;
int64_t rn_e_30;
int64_t rn_e_31;
int64_t rn_e_32;
int64_t rn_e_33;
int64_t rn_e_34;
int64_t rn_e_35;
int64_t rn_e_36;
int64_t rn_e_37;
int64_t rn_e_38;
int64_t rn_e_39;
int64_t rn_e_40;
int64_t rn_e_41;
int64_t rn_e_42;
int64_t rn_e_43;
int64_t rn_e_44;
int64_t rn_e_45;
int64_t rn_e_46;
int64_t rn_e_47;
int64_t rn_e_48;
int64_t rn_e_49;
int64_t rn_e_50;
int64_t rn_e_51;
int64_t rn_e_52;
int64_t rn_e_53;
int64_t rn_e_54;
int64_t rn_e_55;
int64_t rn_e_56;
int64_t rn_e_57;
int64_t rn_e_58;
int64_t rn_e_59;
int64_t rn_e_60;
int64_t rn_e_61;
int64_t rn_e_62;
int64_t rn_e_63;
if ((_Bool)((((rn_e_0 = rn_v_31), (rn_e_1 = INT64_C(0)), rn_e_0 == rn_e_1) || ((rn_e_2 = rn_v_17), (rn_e_3 = INT64_C(0)), rn_e_2 != rn_e_3)))) {
return;
}
int64_t rn_v_85 = INT64_C(0);
while ((_Bool)(((rn_e_4 = rn_v_85), (rn_e_5 = rn_v_31), rn_e_4 < rn_e_5))) {
int64_t rn_v_86 = ((rn_e_6 = rn_v_85), (rn_e_7 = INT64_C(9)), rn_i64_mul(rn_e_6, rn_e_7));
int64_t rn_v_87 = rn_array_get(rn_v_30, ((rn_e_8 = rn_v_86), (rn_e_9 = INT64_C(1)), rn_i64_add(rn_e_8, rn_e_9)));
int64_t rn_v_88 = ((rn_e_10 = rn_v_87), (rn_e_11 = rn_array_get(rn_v_30, ((rn_e_12 = rn_v_86), (rn_e_13 = INT64_C(2)), rn_i64_add(rn_e_12, rn_e_13)))), rn_fn_32(rn_e_10, rn_e_11));
rn_v_12 = rn_array_get(rn_v_30, ((rn_e_14 = rn_v_86), (rn_e_15 = INT64_C(4)), rn_i64_add(rn_e_14, rn_e_15)));
if ((_Bool)((((((rn_e_16 = rn_v_88), (rn_e_17 = INT64_C(0)), rn_e_16 <= rn_e_17) || ((rn_e_18 = rn_array_get(rn_v_29, rn_v_88)), (rn_e_19 = INT64_C(0)), rn_e_18 == rn_e_19)) || ((rn_e_20 = rn_fn_37(rn_v_88)), (rn_e_21 = INT64_C(1)), rn_e_20 != rn_e_21)) || ((rn_e_22 = rn_fn_39(rn_v_88)), (rn_e_23 = INT64_C(0)), rn_e_22 != rn_e_23)))) {
((rn_e_24 = INT64_C(15)), (rn_e_25 = rn_v_87), rn_fn_1(rn_e_24, rn_e_25));
return;
}
if ((_Bool)(((rn_e_28 = ((rn_e_26 = rn_v_88), (rn_e_27 = INT64_C(0)), rn_fn_38(rn_e_26, rn_e_27))), (rn_e_29 = INT64_C(4)), rn_e_28 != rn_e_29))) {
((rn_e_30 = INT64_C(15)), (rn_e_31 = rn_v_87), rn_fn_1(rn_e_30, rn_e_31));
return;
}
rn_array_set(rn_v_30, ((rn_e_32 = rn_v_86), (rn_e_33 = INT64_C(5)), rn_i64_add(rn_e_32, rn_e_33)), rn_v_88);
int64_t rn_v_89 = rn_array_get(rn_v_30, ((rn_e_34 = rn_v_86), (rn_e_35 = INT64_C(6)), rn_i64_add(rn_e_34, rn_e_35)));
if ((_Bool)(((rn_e_36 = rn_v_89), (rn_e_37 = INT64_C(0)), rn_e_36 >= rn_e_37))) {
int64_t rn_v_90 = ((rn_e_38 = rn_v_89), (rn_e_39 = rn_array_get(rn_v_30, ((rn_e_40 = rn_v_86), (rn_e_41 = INT64_C(7)), rn_i64_add(rn_e_40, rn_e_41)))), rn_fn_32(rn_e_38, rn_e_39));
if ((_Bool)(((((rn_e_42 = rn_v_90), (rn_e_43 = INT64_C(0)), rn_e_42 <= rn_e_43) || ((rn_e_44 = rn_array_get(rn_v_29, rn_v_90)), (rn_e_45 = INT64_C(0)), rn_e_44 == rn_e_45)) || ((rn_e_46 = rn_fn_37(rn_v_90)), (rn_e_47 = INT64_C(1)), rn_e_46 != rn_e_47)))) {
((rn_e_48 = INT64_C(16)), (rn_e_49 = rn_v_89), rn_fn_1(rn_e_48, rn_e_49));
return;
}
int64_t rn_v_91 = rn_fn_39(rn_v_90);
if ((_Bool)((((((rn_e_50 = rn_v_91), (rn_e_51 = INT64_C(1)), rn_e_50 != rn_e_51) && ((rn_e_52 = rn_v_91), (rn_e_53 = INT64_C(2)), rn_e_52 != rn_e_53))) || ((rn_e_56 = ((rn_e_54 = rn_v_90), (rn_e_55 = INT64_C(0)), rn_fn_38(rn_e_54, rn_e_55))), (rn_e_57 = INT64_C(7)), rn_e_56 != rn_e_57)))) {
((rn_e_58 = INT64_C(16)), (rn_e_59 = rn_v_89), rn_fn_1(rn_e_58, rn_e_59));
return;
}
rn_array_set(rn_v_30, ((rn_e_60 = rn_v_86), (rn_e_61 = INT64_C(8)), rn_i64_add(rn_e_60, rn_e_61)), rn_v_90);
}
rn_v_85 = ((rn_e_62 = rn_v_85), (rn_e_63 = INT64_C(1)), rn_i64_add(rn_e_62, rn_e_63));
}
rn_fn_17("#ifdef RN_AMBER_STAGE\n#include <inttypes.h>\n#include <stdio.h>\n");
rn_fn_17("static int rn_amber_fuel = 200000;\nstatic void rn_amber_step(void) {\nif (--rn_amber_fuel < 0) { fputs(\"Amber: builder step budget exhausted\\n\", stderr); exit(1); }\n}\n");
rn_fn_17("#else /* RN_AMBER_STAGE */\n/* RN_AMBER_DATA */\n#endif /* RN_AMBER_STAGE */\n");
}
static void rn_fn_133(void) {
int64_t rn_e_0;
int64_t rn_e_1;
int64_t rn_e_2;
int64_t rn_e_3;
int64_t rn_e_4;
int64_t rn_e_5;
int64_t rn_e_6;
int64_t rn_e_7;
int64_t rn_e_8;
int64_t rn_e_9;
int64_t rn_e_10;
int64_t rn_e_11;
int64_t rn_e_12;
int64_t rn_e_13;
int64_t rn_e_14;
int64_t rn_e_15;
int64_t rn_e_16;
int64_t rn_e_17;
int64_t rn_e_18;
int64_t rn_e_19;
int64_t rn_e_20;
int64_t rn_e_21;
int64_t rn_e_22;
int64_t rn_e_23;
int64_t rn_e_24;
int64_t rn_e_25;
int64_t rn_e_26;
int64_t rn_e_27;
int64_t rn_e_28;
int64_t rn_e_29;
int64_t rn_e_30;
int64_t rn_e_31;
int64_t rn_e_32;
int64_t rn_e_33;
if ((_Bool)((((rn_e_0 = rn_v_31), (rn_e_1 = INT64_C(0)), rn_e_0 == rn_e_1) || ((rn_e_2 = rn_v_17), (rn_e_3 = INT64_C(0)), rn_e_2 != rn_e_3)))) {
return;
}
rn_fn_17("#else /* RN_AMBER_STAGE */\nint main(void) {\n");
int64_t rn_v_85 = INT64_C(0);
while ((_Bool)(((rn_e_4 = rn_v_85), (rn_e_5 = rn_v_31), rn_e_4 < rn_e_5))) {
int64_t rn_v_86 = ((rn_e_6 = rn_v_85), (rn_e_7 = INT64_C(9)), rn_i64_mul(rn_e_6, rn_e_7));
int64_t rn_v_87 = rn_array_get(rn_v_30, ((rn_e_8 = rn_v_86), (rn_e_9 = INT64_C(3)), rn_i64_add(rn_e_8, rn_e_9)));
int64_t rn_v_88 = rn_array_get(rn_v_30, rn_v_86);
rn_fn_17("{ rn_i64_array *v = rn_array_alloc(");
rn_fn_29(rn_v_87);
rn_fn_17("); rn_fn_");
rn_fn_29(rn_array_get(rn_v_30, ((rn_e_10 = rn_v_86), (rn_e_11 = INT64_C(5)), rn_i64_add(rn_e_10, rn_e_11))));
rn_fn_17("(v);\n");
int64_t rn_v_89 = rn_array_get(rn_v_30, ((rn_e_12 = rn_v_86), (rn_e_13 = INT64_C(8)), rn_i64_add(rn_e_12, rn_e_13)));
if ((_Bool)(((rn_e_14 = rn_v_89), (rn_e_15 = INT64_C(0)), rn_e_14 != rn_e_15))) {
int64_t rn_v_90 = ((rn_e_16 = rn_fn_39(rn_v_89)), (rn_e_17 = INT64_C(1)), rn_e_16 == rn_e_17);
if ((_Bool)(rn_v_90)) {
rn_fn_17("int64_t cell = rn_fn_");
}
else {
rn_fn_17("if (!rn_fn_");
}
rn_fn_29(rn_v_89);
rn_fn_17("(rn_array_frozen_view(v))");
if ((_Bool)(rn_v_90)) {
rn_fn_17(";\nif (cell != -1) {\n");
}
else {
rn_fn_17(") {\n");
}
rn_fn_17("fputs(\"Amber fuse blown: ");
((rn_e_18 = rn_array_get(rn_v_22, ((rn_e_20 = rn_v_88), (rn_e_21 = INT64_C(5)), rn_i64_mul(rn_e_20, rn_e_21)))), (rn_e_19 = rn_array_get(rn_v_22, ((rn_e_24 = ((rn_e_22 = rn_v_88), (rn_e_23 = INT64_C(5)), rn_i64_mul(rn_e_22, rn_e_23))), (rn_e_25 = INT64_C(1)), rn_i64_add(rn_e_24, rn_e_25)))), rn_fn_23(rn_e_18, rn_e_19));
rn_fn_17(" (fuse ");
((rn_e_26 = rn_array_get(rn_v_30, ((rn_e_28 = rn_v_86), (rn_e_29 = INT64_C(6)), rn_i64_add(rn_e_28, rn_e_29)))), (rn_e_27 = rn_array_get(rn_v_30, ((rn_e_30 = rn_v_86), (rn_e_31 = INT64_C(7)), rn_i64_add(rn_e_30, rn_e_31)))), rn_fn_23(rn_e_26, rn_e_27));
rn_fn_17(")\", stderr);\n");
if ((_Bool)(rn_v_90)) {
rn_fn_17("if (cell >= 0 && cell < rn_array_len(v))\n");
rn_fn_17("fprintf(stderr, \": cell[%\" PRId64 \"] = %\" PRId64, cell, rn_array_get(v, cell));\n");
rn_fn_17("else if (cell != -2) fprintf(stderr, \": invalid fuse result %\" PRId64, cell);\n");
}
rn_fn_17("fputc('\\n', stderr);\nrn_array_free_owned(v); return 1;\n}\n");
}
rn_fn_17("puts(\"static const int64_t rn_amber_cells_");
rn_fn_29(rn_v_88);
rn_fn_17("[] = {\");\n");
rn_fn_17("for (int64_t i = 0; i < rn_array_len(v); ++i) {\nint64_t x = rn_array_get(v, i);\nif (x == INT64_MIN) puts(\"INT64_MIN,\");\nelse if (x < 0) printf(\"-INT64_C(%\" PRId64 \"),\\n\", -x);\nelse printf(\"INT64_C(%\" PRId64 \"),\\n\", x);\n}\nputs(\"};\");\n");
rn_fn_17("puts(\"static const rn_frozen_i64 ");
rn_fn_30(rn_v_88);
rn_fn_17(" = { rn_amber_cells_");
rn_fn_29(rn_v_88);
rn_fn_17(", ");
rn_fn_29(rn_v_87);
rn_fn_17(" };\");\n");
rn_fn_17("rn_array_free_owned(v); }\n");
rn_v_85 = ((rn_e_32 = rn_v_85), (rn_e_33 = INT64_C(1)), rn_i64_add(rn_e_32, rn_e_33));
}
rn_fn_17("return ferror(stdout) || fflush(stdout) != 0;\n}\n#endif /* RN_AMBER_STAGE */\n");
}
static void rn_fn_134(void) {
int64_t rn_e_0;
int64_t rn_e_1;
int64_t rn_e_2;
int64_t rn_e_3;
int64_t rn_e_4;
int64_t rn_e_5;
int64_t rn_e_6;
int64_t rn_e_7;
int64_t rn_e_8;
int64_t rn_e_9;
int64_t rn_e_10;
int64_t rn_e_11;
int64_t rn_e_12;
int64_t rn_e_13;
int64_t rn_e_14;
int64_t rn_e_15;
int64_t rn_e_16;
int64_t rn_e_17;
int64_t rn_e_18;
int64_t rn_e_19;
int64_t rn_e_20;
int64_t rn_e_21;
int64_t rn_e_22;
int64_t rn_e_23;
int64_t rn_e_24;
int64_t rn_e_25;
rn_fn_17("#include \"ran_runtime.h\"\n#include <math.h>\n#include <stdlib.h>\n#include <string.h>\n");
rn_fn_17("#define r_sin(x) sin(x)\n#define r_cos(x) cos(x)\n#define r_sqrt(x) sqrt(x)\n#define r_abs_f64(x) fabs(x)\n#define r_atan2(y,x) atan2(y,x)\n#define r_rand() rn_random_f64()\n");
rn_fn_17("static double rn_bootstrap_fdiv(double left, double right) {\n");
rn_fn_17("if (right != 0.0) return left / right;\nif (isnan(left) || left == 0.0) return NAN;\n");
rn_fn_17("if ((signbit(left) != 0) != (signbit(right) != 0)) return -INFINITY;\nreturn INFINITY;\n}\n");
rn_fn_17("static void rn_bootstrap_release_slot(rn_i64_array **slot) { rn_array_free_owned(*slot); *slot = NULL; }\n");
rn_fn_17("#define r_alloc_array(n) rn_array_alloc(n)\n#define r_free(a) rn_bootstrap_release_slot(&(a))\n#define r_array_len(a) _Generic((a), rn_frozen_i64: rn_frozen_len, default: rn_array_len)(a)\n");
rn_fn_17("#define r_unicode_class(c) rn_unicode_class(c)\n");
rn_fn_17("#define r_text_byte_len(s) rn_text_byte_len(s)\n#define r_text_copy_bytes(a,i,s) rn_text_copy_bytes(a,i,s,0)\n");
rn_fn_17("#define r_read_bytes_into(p,a) rn_read_bytes_into(p,a,0)\n#define r_write_bytes(p,a,n) rn_write_bytes(p,a,n,0)\n");
rn_fn_17("#define r_read_source_into(p,n,a,i) rn_read_source_into(p,n,a,i,0)\n");
rn_fn_17("#define r_read_project_into(e,m,p,n,a,i) rn_read_project_into(e,m,p,n,a,i,0)\n");
rn_fn_17("#define r_argument_into(i,a) rn_argument_into(i,a,0)\n");
rn_fn_17("#define r_source_parent_length(p,n) rn_source_parent_length(p,n,0)\n");
rn_fn_17("#define r_now_ms() rn_now_ms()\n#define r_elapsed_ms(t) rn_elapsed_ms(t)\n#define r_delta_seconds(t) rn_delta_seconds(t)\n");
rn_fn_17("#ifdef __APPLE__\n#define RN_FFI_LABEL(s) \"_\" s\n#else\n#define RN_FFI_LABEL(s) s\n#endif\n");
rn_array_set(rn_v_67, INT64_C(4), INT64_C(1));
rn_fn_67();
rn_fn_129(INT64_C(1));
rn_v_21 = rn_v_25;
rn_fn_130(1);
if ((_Bool)((((rn_e_0 = rn_v_17), (rn_e_1 = INT64_C(0)), rn_e_0 == rn_e_1) && ((rn_e_2 = rn_v_19), (rn_e_3 = INT64_C(0)), rn_e_2 == rn_e_3)))) {
rn_fn_2(INT64_C(4));
}
rn_fn_132();
int64_t rn_v_85 = rn_v_16;
rn_fn_130(0);
rn_fn_107(rn_v_85);
if ((_Bool)(((rn_e_4 = rn_v_31), (rn_e_5 = INT64_C(0)), rn_e_4 != rn_e_5))) {
rn_fn_17("#ifndef RN_AMBER_STAGE\n");
}
rn_fn_17("int main(int argc, char **argv) {\nrn_set_arguments(argc, argv);\n");
int64_t rn_v_86 = rn_v_16;
rn_v_72 = INT64_C(0);
rn_v_73 = INT64_C(0);
rn_v_77 = INT64_C(0);
rn_fn_129(INT64_C(2));
rn_fn_89(rn_v_86);
((rn_e_6 = rn_v_86), (rn_e_7 = INT64_C(0)), rn_fn_44(rn_e_6, rn_e_7));
rn_fn_17("rn_fn_");
rn_fn_29(rn_v_19);
rn_fn_17("();\n");
if ((_Bool)(((rn_e_8 = rn_v_40), (rn_e_9 = INT64_C(0)), rn_e_8 != rn_e_9))) {
rn_fn_17("for (int rn_i = 0; rn_i < ");
rn_fn_29(rn_v_40);
rn_fn_17("; ++rn_i) { if (rn_await(&rn_tasks[rn_i]) != 0) rn_task_failed = 1; }\n");
}
int64_t rn_v_87 = INT64_C(0);
rn_v_87 = rn_v_21;
while ((_Bool)((((rn_e_10 = rn_v_87), (rn_e_11 = INT64_C(0)), rn_e_10 > rn_e_11) && ((rn_e_12 = rn_v_17), (rn_e_13 = INT64_C(0)), rn_e_12 == rn_e_13)))) {
rn_v_87 = ((rn_e_14 = rn_v_87), (rn_e_15 = INT64_C(1)), rn_i64_sub(rn_e_14, rn_e_15));
int64_t rn_v_88 = rn_array_get(rn_v_22, ((rn_e_18 = ((rn_e_16 = rn_v_87), (rn_e_17 = INT64_C(5)), rn_i64_mul(rn_e_16, rn_e_17))), (rn_e_19 = INT64_C(2)), rn_i64_add(rn_e_18, rn_e_19)));
if ((_Bool)(((rn_e_20 = rn_array_get(rn_v_67, rn_v_88)), (rn_e_21 = INT64_C(0)), rn_e_20 != rn_e_21))) {
((rn_e_22 = rn_v_87), (rn_e_23 = rn_v_88), rn_fn_70(rn_e_22, rn_e_23));
}
}
if ((_Bool)(((rn_e_24 = rn_v_40), (rn_e_25 = INT64_C(0)), rn_e_24 == rn_e_25))) {
rn_fn_17("return 0;\n}\n");
}
else {
rn_fn_17("return rn_task_failed;\n}\n");
}
rn_fn_133();
}
static int64_t rn_fn_135(void) {
int64_t rn_e_0;
int64_t rn_e_1;
rn_i64_array *rn_e_2;
int64_t rn_e_3;
const char *rn_e_4;
rn_i64_array *rn_e_5;
int64_t rn_e_6;
int64_t rn_e_7;
int64_t rn_e_8;
int64_t rn_e_9;
int64_t rn_e_10;
int64_t rn_e_11;
int64_t rn_e_12;
int64_t rn_e_13;
int64_t rn_e_14;
int64_t rn_e_15;
int64_t rn_e_16;
if ((_Bool)(((rn_e_0 = rn_v_7), (rn_e_1 = rn_i64_neg(INT64_C(1))), rn_e_0 == rn_e_1))) {
return ((rn_e_2 = rn_v_5), (rn_e_3 = INT64_C(0)), (rn_e_4 = "input.rn"), r_text_copy_bytes(rn_e_2, rn_e_3, rn_e_4));
}
rn_v_8 = ((rn_e_5 = rn_v_6), (rn_e_6 = rn_v_7), r_source_parent_length(rn_e_5, rn_e_6));
int64_t rn_v_85 = ((rn_e_7 = rn_v_7), (rn_e_8 = rn_v_8), rn_i64_sub(rn_e_7, rn_e_8));
if ((_Bool)(((rn_e_9 = rn_v_85), (rn_e_10 = INT64_C(240)), rn_e_9 > rn_e_10))) {
return INT64_C(0);
}
int64_t rn_v_86 = INT64_C(0);
while ((_Bool)(((rn_e_11 = rn_v_86), (rn_e_12 = rn_v_85), rn_e_11 < rn_e_12))) {
rn_array_set(rn_v_5, rn_v_86, rn_array_get(rn_v_6, ((rn_e_13 = rn_v_8), (rn_e_14 = rn_v_86), rn_i64_add(rn_e_13, rn_e_14))));
rn_v_86 = ((rn_e_15 = rn_v_86), (rn_e_16 = INT64_C(1)), rn_i64_add(rn_e_15, rn_e_16));
}
return rn_v_85;
rn_missing_return("bootstrap function");
return 0;
}
static void rn_fn_136(void) {
int64_t rn_e_0;
rn_i64_array *rn_e_1;
int64_t rn_e_2;
rn_i64_array *rn_e_3;
int64_t rn_e_4;
int64_t rn_e_5;
int64_t rn_e_6;
int64_t rn_e_7;
int64_t rn_e_8;
int64_t rn_e_9;
int64_t rn_e_10;
int64_t rn_e_11;
int64_t rn_e_12;
int64_t rn_e_13;
int64_t rn_e_14;
int64_t rn_e_15;
int64_t rn_e_16;
int64_t rn_e_17;
int64_t rn_e_18;
int64_t rn_e_19;
int64_t rn_e_20;
int64_t rn_e_21;
int64_t rn_e_22;
int64_t rn_e_23;
int64_t rn_e_24;
int64_t rn_e_25;
int64_t rn_e_26;
int64_t rn_e_27;
int64_t rn_e_28;
int64_t rn_e_29;
int64_t rn_e_30;
int64_t rn_e_31;
int64_t rn_e_32;
const char *rn_e_33;
rn_i64_array *rn_e_34;
int64_t rn_e_35;
struct rn_enum_2 rn_match_0;
rn_v_7 = ((rn_e_0 = INT64_C(0)), (rn_e_1 = rn_v_6), r_argument_into(rn_e_0, rn_e_1));
int64_t rn_v_85 = ((rn_e_2 = INT64_C(1)), (rn_e_3 = rn_v_5), r_argument_into(rn_e_2, rn_e_3));
if ((_Bool)(((((rn_e_4 = rn_v_7), (rn_e_5 = rn_i64_neg(INT64_C(2))), rn_e_4 <= rn_e_5) || ((rn_e_6 = rn_v_7), (rn_e_7 = INT64_C(0)), rn_e_6 == rn_e_7)) || ((rn_e_8 = rn_v_85), (rn_e_9 = rn_i64_neg(INT64_C(1))), rn_e_8 != rn_e_9)))) {
((rn_e_10 = INT64_C(12)), (rn_e_11 = INT64_C(0)), rn_fn_1(rn_e_10, rn_e_11));
}
else {
int64_t rn_v_86 = rn_fn_135();
((rn_e_12 = rn_v_86), (rn_e_13 = INT64_C(0)), (rn_e_14 = INT64_C(0)), rn_fn_128(rn_e_12, rn_e_13, rn_e_14));
}
if ((_Bool)(((rn_e_15 = rn_v_17), (rn_e_16 = INT64_C(0)), rn_e_15 == rn_e_16))) {
rn_fn_134();
}
struct rn_enum_2 rn_v_86 = (struct rn_enum_2){ .tag = INT64_C(0) };
if ((_Bool)(((rn_e_17 = rn_v_17), (rn_e_18 = INT64_C(0)), rn_e_17 != rn_e_18))) {
int64_t rn_v_87 = INT64_C(0);
int64_t rn_v_88 = INT64_C(0);
int64_t rn_v_89 = INT64_C(0);
rn_v_89 = rn_array_get(rn_v_2, ((rn_e_19 = rn_v_13), (rn_e_20 = INT64_C(6)), rn_i64_mul(rn_e_19, rn_e_20)));
rn_v_87 = INT64_C(1);
rn_v_88 = INT64_C(1);
while ((_Bool)(((rn_e_21 = rn_v_89), (rn_e_22 = rn_v_18), rn_e_21 < rn_e_22))) {
if ((_Bool)(((rn_e_23 = rn_array_get(rn_v_1, rn_v_89)), (rn_e_24 = INT64_C(10)), rn_e_23 == rn_e_24))) {
rn_v_87 = ((rn_e_25 = rn_v_87), (rn_e_26 = INT64_C(1)), rn_i64_add(rn_e_25, rn_e_26));
rn_v_88 = INT64_C(1);
}
else {
rn_v_88 = ((rn_e_27 = rn_v_88), (rn_e_28 = INT64_C(1)), rn_i64_add(rn_e_27, rn_e_28));
}
rn_v_89 = ((rn_e_29 = rn_v_89), (rn_e_30 = INT64_C(1)), rn_i64_add(rn_e_29, rn_e_30));
}
rn_v_86 = (struct rn_enum_2){ .tag = INT64_C(1), .data.v1 = { ((rn_e_31 = rn_v_17), (rn_e_32 = INT64_C(100)), rn_i64_add(rn_e_31, rn_e_32)), rn_v_87, rn_v_88 } };
}
{
rn_match_0 = rn_v_86;
if (rn_match_0.tag == 0) {
int64_t rn_v_87 = ((rn_e_33 = "output.c"), (rn_e_34 = rn_v_14), (rn_e_35 = rn_v_16), r_write_bytes(rn_e_33, rn_e_34, rn_e_35));
if ((_Bool)(rn_v_87)) {
rn_print_i64(INT64_C(1));
}
}
else if (rn_match_0.tag == 1) {
rn_fn_131(rn_v_13);
rn_print_i64(rn_match_0.data.v1.f0);
rn_print_i64(rn_match_0.data.v1.f1);
rn_print_i64(rn_match_0.data.v1.f2);
}
}
{
r_free(rn_v_1);
r_free(rn_v_14);
r_free(rn_v_15);
r_free(rn_v_2);
r_free(rn_v_3);
r_free(rn_v_4);
r_free(rn_v_5);
r_free(rn_v_6);
r_free(rn_v_22);
r_free(rn_v_23);
r_free(rn_v_24);
r_free(rn_v_27);
r_free(rn_v_28);
r_free(rn_v_29);
r_free(rn_v_30);
r_free(rn_v_53);
r_free(rn_v_54);
r_free(rn_v_55);
r_free(rn_v_56);
r_free(rn_v_60);
r_free(rn_v_61);
r_free(rn_v_62);
r_free(rn_v_70);
r_free(rn_v_64);
r_free(rn_v_65);
r_free(rn_v_66);
r_free(rn_v_67);
r_free(rn_v_74);
r_free(rn_v_78);
r_free(rn_v_79);
r_free(rn_v_80);
r_free(rn_v_42);
}
}
int main(int argc, char **argv) {
rn_set_arguments(argc, argv);
rn_v_0 = (struct rn_t_17 ){.r_field_0 = INT64_C(0), .r_field_1 = INT64_C(0), .r_field_2 = INT64_C(0), .r_field_3 = INT64_C(0)};
rn_v_1 = r_alloc_array(INT64_C(262144));
rn_v_2 = r_alloc_array(INT64_C(384));
rn_v_3 = r_alloc_array(INT64_C(64));
rn_v_4 = r_alloc_array(INT64_C(15360));
rn_v_5 = r_alloc_array(INT64_C(240));
rn_v_6 = r_alloc_array(INT64_C(4096));
rn_v_7 = INT64_C(0);
rn_v_8 = INT64_C(0);
rn_v_9 = INT64_C(0);
rn_v_10 = INT64_C(0);
rn_v_11 = INT64_C(0);
rn_v_12 = INT64_C(0);
rn_v_13 = INT64_C(0);
rn_v_14 = r_alloc_array(INT64_C(1000000));
rn_v_15 = r_alloc_array(INT64_C(309));
rn_v_16 = INT64_C(0);
rn_v_17 = INT64_C(0);
rn_v_18 = INT64_C(0);
rn_v_19 = INT64_C(0);
rn_v_20 = 0;
rn_v_21 = INT64_C(0);
rn_v_22 = r_alloc_array(INT64_C(10240));
rn_v_23 = r_alloc_array(INT64_C(10245));
rn_v_24 = r_alloc_array(INT64_C(8192));
rn_v_25 = INT64_C(0);
rn_v_26 = INT64_C(0);
rn_v_27 = r_alloc_array(INT64_C(2049));
rn_v_28 = r_alloc_array(INT64_C(2049));
rn_v_29 = r_alloc_array(INT64_C(2049));
rn_v_30 = r_alloc_array(INT64_C(288));
rn_v_31 = INT64_C(0);
rn_v_32 = INT64_C(0);
rn_v_33 = INT64_C(0);
rn_v_34 = INT64_C(0);
rn_v_35 = INT64_C(0);
rn_v_36 = INT64_C(0);
rn_v_37 = INT64_C(0);
rn_v_38 = 0;
rn_v_39 = 0;
rn_v_40 = INT64_C(0);
rn_v_41 = INT64_C(0);
rn_v_42 = r_alloc_array(INT64_C(1000000));
rn_v_43 = INT64_C(0);
rn_v_44 = INT64_C(0);
rn_v_45 = INT64_C(0);
rn_v_46 = INT64_C(0);
rn_v_47 = 0;
rn_v_48 = 0;
rn_v_49 = 0;
rn_v_50 = 0;
rn_v_51 = 0;
rn_v_52 = 0;
rn_v_53 = r_alloc_array(INT64_C(3078));
rn_v_54 = r_alloc_array(INT64_C(529));
rn_v_55 = r_alloc_array(INT64_C(12288));
rn_v_56 = r_alloc_array(INT64_C(4096));
rn_v_57 = INT64_C(0);
rn_v_58 = INT64_C(0);
rn_v_59 = INT64_C(0);
rn_v_60 = r_alloc_array(INT64_C(3078));
rn_v_61 = r_alloc_array(INT64_C(16384));
rn_v_62 = r_alloc_array(INT64_C(32768));
rn_v_63 = INT64_C(0);
rn_v_64 = r_alloc_array(INT64_C(6144));
rn_v_65 = r_alloc_array(INT64_C(1024));
rn_v_66 = r_alloc_array(INT64_C(1024));
rn_v_67 = r_alloc_array(INT64_C(1537));
rn_v_68 = INT64_C(0);
rn_v_69 = INT64_C(0);
rn_v_70 = r_alloc_array(INT64_C(8192));
rn_v_71 = INT64_C(0);
rn_v_72 = INT64_C(0);
rn_v_73 = INT64_C(0);
rn_v_74 = r_alloc_array(INT64_C(8192));
rn_v_75 = 1;
rn_v_76 = 0;
rn_v_77 = INT64_C(0);
rn_v_78 = r_alloc_array(INT64_C(1000000));
rn_v_79 = r_alloc_array(INT64_C(8192));
rn_v_80 = r_alloc_array(INT64_C(64));
rn_v_81 = INT64_C(0);
rn_v_82 = INT64_C(0);
rn_v_83 = INT64_C(0);
rn_v_84 = INT64_C(0);
rn_fn_136();
rn_refs_4(&rn_v_80, 0);
rn_refs_4(&rn_v_79, 0);
rn_refs_4(&rn_v_78, 0);
rn_refs_4(&rn_v_74, 0);
rn_refs_4(&rn_v_70, 0);
rn_refs_4(&rn_v_67, 0);
rn_refs_4(&rn_v_66, 0);
rn_refs_4(&rn_v_65, 0);
rn_refs_4(&rn_v_64, 0);
rn_refs_4(&rn_v_62, 0);
rn_refs_4(&rn_v_61, 0);
rn_refs_4(&rn_v_60, 0);
rn_refs_4(&rn_v_56, 0);
rn_refs_4(&rn_v_55, 0);
rn_refs_4(&rn_v_54, 0);
rn_refs_4(&rn_v_53, 0);
rn_refs_4(&rn_v_42, 0);
rn_refs_4(&rn_v_30, 0);
rn_refs_4(&rn_v_29, 0);
rn_refs_4(&rn_v_28, 0);
rn_refs_4(&rn_v_27, 0);
rn_refs_4(&rn_v_24, 0);
rn_refs_4(&rn_v_23, 0);
rn_refs_4(&rn_v_22, 0);
rn_refs_4(&rn_v_15, 0);
rn_refs_4(&rn_v_14, 0);
rn_refs_4(&rn_v_6, 0);
rn_refs_4(&rn_v_5, 0);
rn_refs_4(&rn_v_4, 0);
rn_refs_4(&rn_v_3, 0);
rn_refs_4(&rn_v_2, 0);
rn_refs_4(&rn_v_1, 0);
return 0;
}
