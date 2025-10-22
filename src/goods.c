#include "lvgl/lvgl.h"
#include "lvgl/demos/lv_demos.h"
#include "goods.h"
#include "ui.h"
#include <stdio.h>
#include "membership.h"
#include "ui.h"
#include "payment.h"
/*
商品
*/
PurchasedBox purchased_list[100];
int purchased_count = 0;

PreorderBox preorder_list[100];
int preorder_count = 0;

// ======= 商品数据 =======
Product popmart_products[12] = {
    { &bilndboxone,  "box1", 5 ,199,1000},
    { &bilndboxtwo,  "box2", 3 ,1499,1000},
    { &bilndboxthree,"box3", 8 ,1499,1000},
    { &bilndboxfour, "box4", 2 ,19,1000},
    { &bilndboxfive, "box5", 4 ,488,1000},
    { &bilndboxsix,  "box6", 6 ,1499,1000},
    { &bilndboxseven,"box7", 1 ,99,1000},
    { &bilndboxeight,"box8", 9 ,9,1000},
    { &bilndboxnine, "box9", 0 ,19,1000},
    { &bilndboxten,  "box10",7 ,1499,1000},
    { &bilndboxeleven,"box11",5 ,1499,1000},
    { &bilndboxtwelve,"box12",4 ,1499,1000}
};
//预购盲盒数据
Preorderproduct popmart_products_preorder[12] = {
    { &pre_oderbilndboxone,  "box1",1499,1000,"2025-08-14"},
    { &pre_oderbilndboxtwo,  "box2",1499,1000,"2025-08-14"},
    { &pre_oderbilndboxthree,"box3",1499,1000,"2025-08-14"},
    { &pre_oderbilndboxfour, "box4",1499,1000,"2025-08-14"},
    { &pre_oderbilndboxfive, "box5",1499,1000,"2025-08-14"},
    { &pre_oderbilndboxsix,  "box6",1499,1000,"2025-08-14"},
    { &pre_oderbilndboxseven,"box7",1499,1000,"2025-08-14"},
    { &pre_oderbilndboxeight,"box8",1499,1000,"2025-08-14"},
    { &pre_oderbilndboxnine, "box9",1499,1000,"2025-08-14"},
    { &pre_oderbilndboxten,  "box10",1499,1000,"2025-08-14"},
    { &pre_oderbilndboxeleven,"box11",1499,1000,"2025-08-14"},
    { &pre_oderbilndboxtwelve,"box12",1499,1000,"2025-08-14"}
};

// // 存储库存标签的全局数组
lv_obj_t *popmart_stock_labels[12];

//浏览商品细节
void goods_display_all(lv_obj_t *parent) {
    ensure_chs_style();

    //加载数组图片
    for(int i=0; i<12; i++) {
        lv_obj_t *pic = lv_img_create(parent);
        lv_img_set_src(pic, popmart_products[i].img_src);
        lv_obj_set_pos(pic, buypopmart_pos[i][0], buypopmart_pos[i][1]);

        // 创建事件  点击图片后可以进入商品的详情信息
        lv_obj_add_event_cb(pic, event_popmartbuy_select, LV_EVENT_CLICKED, (void*)(uintptr_t)i);
        lv_obj_add_flag(pic, LV_OBJ_FLAG_CLICKABLE);

        // 库存标签
        char buf[32];
        snprintf(buf, sizeof(buf), "库存: %d", popmart_products[i].stock);
        //库存标签存储在goods.h文件中
        popmart_stock_labels[i] = lv_label_create(parent);
        lv_obj_add_style(popmart_stock_labels[i], &style_chs, 0);
        lv_label_set_text(popmart_stock_labels[i], buf);
        lv_obj_align_to(popmart_stock_labels[i], pic, LV_ALIGN_OUT_BOTTOM_MID, 0, 5);
        
    }
}

//预购盲盒浏览功能
void preorder_goods_display_all(lv_obj_t *parent){
    ensure_chs_style();

    //加载数组图片
    for(int i=0; i<12; i++) {
        lv_obj_t *pic = lv_img_create(parent);
        lv_img_set_src(pic, popmart_products_preorder[i].img_src);
        lv_obj_set_pos(pic, pre_orderpopmart_pos[i][0], pre_orderpopmart_pos[i][1]);

        // 创建事件  点击图片后可以进入商品的详情信息
        lv_obj_add_event_cb(pic, event_popmartpreorder_select, LV_EVENT_CLICKED, (void*)(uintptr_t)i);
        lv_obj_add_flag(pic, LV_OBJ_FLAG_CLICKABLE);
    }
}

//回收盲盒功能
void recycle_box(const char *box_name) {
    printf("DEBUG: purchased_count=%d\n", purchased_count);
    printf("DEBUG: 输入回收名称: %s\n", box_name);

    int total_points_earned = 0;
    int found = 0;

    for (int i = 0; i < purchased_count; i++) {
        if (strcmp(purchased_list[i].name, box_name) == 0 && purchased_list[i].is_recycled == 0) {
            total_points_earned += purchased_list[i].price; // 每个盲盒的价格转积分
            purchased_list[i].is_recycled = 1; // 标记已回收
            found = 1;
        }
    }

    if (found) {
        if (current_member_index >= 0) {
            member_list[current_member_index].points += total_points_earned;
            printf("[回收系统] 会员获得 %d 积分，总积分 %d\n",
                   total_points_earned, member_list[current_member_index].points);
        } else {
            temp_points += total_points_earned;
            printf("[回收系统] 临时用户获得 %d 积分，当前临时积分 %d\n",
                   total_points_earned, temp_points);
        }
        show_popup("回收成功！", btn_go_to_main_page);
    } else {
        show_popup("该盲盒未购买或已全部回收！", btn_hold_page);
    }
}

//购买成功记录
void record_purchase(int product_index) {
    if (purchased_count < 100) {
        strncpy(purchased_list[purchased_count].name,
                popmart_products[product_index].name,
                sizeof(purchased_list[purchased_count].name) - 1);
        purchased_list[purchased_count].name[sizeof(purchased_list[purchased_count].name) - 1] = '\0';

        purchased_list[purchased_count].price = popmart_products[product_index].price;
        purchased_list[purchased_count].is_recycled = 0;

        purchased_count++;

        printf("[购买记录] 已保存盲盒: %s, 价格: %d, 当前总数: %d\n",
               purchased_list[purchased_count-1].name,
               purchased_list[purchased_count-1].price,
               purchased_count);
    } else {
        printf("[购买记录] 购买列表已满，无法记录更多盲盒！\n");
    }
}

// 积分兑换成功记录
void record_exchange(int product_index, int points_used) {
    if (purchased_count < 100) {
        strncpy(purchased_list[purchased_count].name,
                popmart_products[product_index].name,
                sizeof(purchased_list[purchased_count].name) - 1);
        purchased_list[purchased_count].name[sizeof(purchased_list[purchased_count].name) - 1] = '\0';

        // 这里用积分消耗值代替价格
        purchased_list[purchased_count].price = points_used;
        purchased_list[purchased_count].is_recycled = 0;

        purchased_count++;

        printf("[兑换记录] 已保存盲盒: %s, 消耗积分: %d, 当前总数: %d\n",
               purchased_list[purchased_count-1].name,
               purchased_list[purchased_count-1].price,
               purchased_count);
    } else {
        printf("[兑换记录] 购买列表已满，无法记录更多盲盒！\n");
    }
}

//预购记录
void record_preorder(int product_index, const char *pickup_date) {
    if (preorder_count < 100) {
        strncpy(preorder_list[preorder_count].name, 
                popmart_products_preorder[product_index].name, 
                sizeof(preorder_list[preorder_count].name) - 1);

        preorder_list[preorder_count].price = popmart_products_preorder[product_index].price;
        preorder_list[preorder_count].points = popmart_products_preorder[product_index].points;
        strncpy(preorder_list[preorder_count].pickup_date, pickup_date, sizeof(preorder_list[preorder_count].pickup_date) - 1);
        preorder_list[preorder_count].is_picked = 0;

        preorder_count++;
        printf("[预购记录] 已保存: %s, 取货日期: %s, 当前总数: %d\n",
               preorder_list[preorder_count-1].name,
               preorder_list[preorder_count-1].pickup_date,
               preorder_count);
    } else {
        printf("[预购记录] 预购列表已满！\n");
    }
}