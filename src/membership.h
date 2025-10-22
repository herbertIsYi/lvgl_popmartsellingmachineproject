#ifndef MEMBERSHIP_H
#define MEMBERSHIP_H
/*
会员
*/

//会员结构体
typedef struct{
    char phonenumber[32];//注册会员手机号
    int balance;           // 余额
    int points;            // 所获得的积分
}Membership;

//注册结构体
typedef struct {
    lv_obj_t *ta_vipuser;
    lv_obj_t *ta_vipcode;//注册会员验证码
} vip_form_t;

// 全局会员列表
#define MAX_MEMBERS 100
extern Membership member_list[MAX_MEMBERS];
extern int member_count;
extern int current_member_index;

// 功能判断函数声明
int is_phone_registered(const char *phone);//手机注册功能判断
void add_member(const char *phone);//注册会员功能
int find_member_index_by_phone(const char *phone);//根据手机号找到会员下标


#endif