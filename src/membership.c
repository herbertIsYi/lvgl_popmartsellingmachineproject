#include "lvgl/lvgl.h"
#include "lvgl/demos/lv_demos.h"
#include "membership.h"
#include "ui.h"
#include "goods.h"
#include <stdio.h>
#include <string.h>
/*
会员模块
*/
//定义全局变量以及结构体
Membership member_list[MAX_MEMBERS];
int member_count = 0;

// 判断手机号是否已注册
int is_phone_registered(const char *phone) {
    for (int i = 0; i < member_count; i++) {
        if (strcmp(member_list[i].phonenumber, phone) == 0) {
            return 1; // 已注册
        }
    }
    return 0; // 未注册
}

// 添加新会员
void add_member(const char *phone) {
    if (member_count >= MAX_MEMBERS) return;

    strcpy(member_list[member_count].phonenumber, phone);
    member_list[member_count].balance = 0;  // 初始化余额
    member_list[member_count].points = 0;   // 积分初始化为 0
    member_count++;

    printf("[会员系统] 新会员注册成功: %s (余额: %d 元)\n", phone, 0);
}

// 根据手机号找到会员下标
int find_member_index_by_phone(const char *phone) {
    for (int i = 0; i < member_count; i++) {
        if (strcmp(member_list[i].phonenumber, phone) == 0) {
            return i;
        }
    }
    return -1; // 没找到
}
