#include "lvgl/lvgl.h"
#include "lvgl/demos/lv_demos.h"
#include "payment.h"
#include "membership.h"
#include "ui.h"
#include "goods.h"
#include <stdio.h>
#include <unistd.h>
#include <stdlib.h>
#include <time.h>
#include <pthread.h>
#include <sys/types.h>
#include <sys/stat.h>
/*
支付方法
*/

int selected_product_index = -1; // 记录当前购买商品索引

// int purchased_count = 0;

//键盘事件
static void textarea_event_cb(lv_event_t *e) {
    lv_obj_t *ta = lv_event_get_target(e);
    lv_event_code_t code = lv_event_get_code(e);

    if(code == LV_EVENT_FOCUSED) {
        if(kb) lv_obj_del(kb);
        kb = lv_keyboard_create(lv_scr_act());
        lv_obj_align(kb, LV_ALIGN_BOTTOM_MID, 0, 0);
        lv_keyboard_set_textarea(kb, ta);
    } else if(code == LV_EVENT_DEFOCUSED) {
        if(kb) {
            lv_obj_del(kb);
            kb = NULL;
        }
    }
}
//弹窗关闭事件
static void btn_back_to_popmartpage_cb(lv_event_t *e){
    lv_obj_t *msg = lv_event_get_user_data(e);
    lv_msgbox_close(msg); // 正确关闭 msgbox，包含模态遮罩销毁
    main_page();
}

//返回首页事件
static void popup_paysuccess_adsscreen(lv_event_t *e){
    lv_obj_t *msg = lv_event_get_user_data(e);
    lv_msgbox_close(msg); // 正确关闭 msgbox，包含模态遮罩销毁

    // 创建一个新的屏幕来显示广告，确保干净无缓存
    lv_obj_t *ads_scr = lv_obj_create(NULL);
    lv_scr_load(ads_scr);
    // 加载广告轮播
    ads_playing(ads_scr);
    
}
static void popup_payfail_adsscreen(lv_event_t *e){
    lv_obj_t *msg = lv_event_get_user_data(e);
    lv_msgbox_close(msg); // 正确关闭 msgbox，包含模态遮罩销毁

    // 创建一个新的屏幕来显示广告，确保干净无缓存
    lv_obj_t *ads_scr = lv_obj_create(NULL);
    lv_scr_load(ads_scr);
    // 加载广告轮播
    ads_playing(ads_scr); 

}

//确认支付按钮回调
static void btn_confirm_wechatpay_cb(lv_event_t *e)
{
    int idx = (int)(uintptr_t)lv_event_get_user_data(e);

    // 检查库存
    if (selected_quantity > popmart_products[idx].stock) {
        printf("库存不足！库存=%d, 购买=%d个\n", popmart_products[idx].stock, selected_quantity);
        show_popup("库存不足，无法购买这么多数量！", popup_payfail_adsscreen);
        return;
    }

    // 扣减库存
    popmart_products[idx].stock -= selected_quantity;

    // 刷新浏览界面库存标签
    if (popmart_stock_labels[idx]) {
        lv_label_set_text_fmt(popmart_stock_labels[idx], "库存: %d", popmart_products[idx].stock);
    }

    printf("支付完成：商品[%s] 剩余库存 %d\n",
           popmart_products[idx].name,
           popmart_products[idx].stock);
    
    // 循环记录每一个盲盒
    for (int i = 0; i < selected_quantity; i++) {
        record_purchase(idx);
    }

    // 弹出提示框，确认后回到广告界面
    show_popup("付款成功,点击确定退出!", popup_paysuccess_adsscreen);
}
static void btn_confirm_aliyunpay_cb(lv_event_t *e)
{
    int idx = (int)(uintptr_t)lv_event_get_user_data(e);
    // 库存减少
    if (popmart_products[idx].stock <= 0) {
        printf("无法购买,该商品缺货!\n");
        // 弹出提示框，确认后回到广告界面
        show_popup("该商品售罄,正在联系商家补货,点击确定返回", popup_payfail_adsscreen);
        return;
    }
    // popmart_products[idx].stock--;
    popmart_products[idx].stock -= selected_quantity;


    printf("支付完成：商品[%s] 剩余库存 %d\n",
           popmart_products[idx].name,
           popmart_products[idx].stock);

    // 循环记录每一个盲盒
    for (int i = 0; i < selected_quantity; i++) {
        record_purchase(idx);
    }
    
    // 弹出提示框，确认后回到广告界面
    show_popup("付款成功,点击确定退出!", popup_paysuccess_adsscreen);
}
//会员支付
static void btn_confirm_membershippay_cb(lv_event_t *e){
    lv_obj_t *ta_user = lv_event_get_user_data(e);
    const char *phone = lv_textarea_get_text(ta_user);

    // 查找会员
    int member_idx = -1;
    for (int i = 0; i < member_count; i++) {
        if (strcmp(member_list[i].phonenumber, phone) == 0) {
            member_idx = i;
            break;
        }
    }

    if (member_idx == -1) {
        show_popup("账号不存在", NULL);
        return;
    }

    Membership *m = &member_list[member_idx];
    int price = popmart_products[selected_product_index].price; 

    if (m->balance < price) {
        show_popup("余额不足，请充值", NULL);
        return;
    }

    // 扣费
    m->balance -= price;

    char buf[64];
    sprintf(buf, "支付成功！剩余余额: %d $", m->balance);
    show_popup(buf, NULL);

    printf("[会员支付] %s 支付成功，扣除 %d $，剩余 %d $\n",
           m->phonenumber, price, m->balance);
}

//微信支付页面
void wechatpay(int idx)
{
    //加入判断，如果超出商品范围(以防万一)则直接在终端输出。
    if (idx < 0 || idx >= 12) {
        printf("微信支付:商品索引无效!idx=%d\n", idx);
        return;
    }

    printf("微信支付：商品[%s],价格 %d 元,库存 %d\n",
           popmart_products[idx].name,
           popmart_products[idx].price,
           popmart_products[idx].stock);

    // 这里可以弹出一个支付界面
    lv_obj_t *pay_scr = lv_obj_create(NULL);
    lv_scr_load(pay_scr);
    //加载付款二维码
    // 创建一个图片对象
    lv_obj_t *img_obj = lv_img_create(pay_scr);
    lv_img_set_src(img_obj, &wechatpaypic);
    lv_obj_align(img_obj, LV_ALIGN_TOP_MID, 0, 0);

    //背景设置
    lv_obj_set_style_bg_color(pay_scr, lv_color_hex(0x000000), 0);      // 渐变起始色（顶部，黑色）
    lv_obj_set_style_bg_grad_color(pay_scr, lv_color_hex(0x333333), 0); // 渐变结束色（底部，深灰色）
    lv_obj_set_style_bg_grad_dir(pay_scr, LV_GRAD_DIR_VER, 0);          // 渐变方向：垂直

    //设置按钮
    lv_obj_t * confirmlabel;//预购盲盒
    lv_obj_t * btn_confirm = lv_btn_create(pay_scr);
    lv_obj_align(btn_confirm, LV_ALIGN_CENTER, 270, 200);
    lv_obj_remove_flag(btn_confirm, LV_OBJ_FLAG_PRESS_LOCK);
    
    confirmlabel = lv_label_create(btn_confirm);
    lv_obj_add_style(confirmlabel,&style_chs,0);
    lv_label_set_text(confirmlabel,"确定");
    lv_obj_center(confirmlabel);
    //点击事件(模拟支付成功)
    lv_obj_add_event_cb(btn_confirm, btn_confirm_wechatpay_cb, LV_EVENT_CLICKED, (void*)(uintptr_t)idx);
}

//支付宝支付
void aliyunpay(int idx)
{
    //加入判断，如果超出商品范围(以防万一)则直接在终端输出。
    if (idx < 0 || idx >= 12) {
        printf("微信支付:商品索引无效!idx=%d\n", idx);
        return;
    }

    printf("微信支付：商品[%s],价格 %d 元,库存 %d\n",
           popmart_products[idx].name,
           popmart_products[idx].price,
           popmart_products[idx].stock);

    // 这里可以弹出一个支付界面
    lv_obj_t *pay_scr = lv_obj_create(NULL);
    lv_scr_load(pay_scr);
    //加载付款二维码
    // 创建一个图片对象
    lv_obj_t *img_obj = lv_img_create(pay_scr);
    lv_img_set_src(img_obj, &alipaypic);
    lv_obj_align(img_obj, LV_ALIGN_TOP_MID, 0, 0);

    //背景设置
    lv_obj_set_style_bg_color(pay_scr, lv_color_hex(0x000000), 0);      // 渐变起始色（顶部，黑色）
    lv_obj_set_style_bg_grad_color(pay_scr, lv_color_hex(0x333333), 0); // 渐变结束色（底部，深灰色）
    lv_obj_set_style_bg_grad_dir(pay_scr, LV_GRAD_DIR_VER, 0);          // 渐变方向：垂直

    //设置按钮
    lv_obj_t * confirmlabel;//预购盲盒
    lv_obj_t * btn_confirm = lv_btn_create(pay_scr);
    lv_obj_align(btn_confirm, LV_ALIGN_CENTER, 270, 200);
    lv_obj_remove_flag(btn_confirm, LV_OBJ_FLAG_PRESS_LOCK);
    
    confirmlabel = lv_label_create(btn_confirm);
    lv_obj_add_style(confirmlabel,&style_chs,0);
    lv_label_set_text(confirmlabel,"确定");
    lv_obj_center(confirmlabel);
    //点击事件(模拟支付成功)
    lv_obj_add_event_cb(btn_confirm, btn_confirm_aliyunpay_cb, LV_EVENT_CLICKED, (void*)(uintptr_t)idx);
}

//会员卡支付页面
void membershippay(int product_index){
    if (current_member_index < 0 || current_member_index >= member_count) {
        show_popup("请先登录会员账号！", btn_hold_page);
        return;
    }

    // 单位修正：价格从分转换为元
    int total_price = (popmart_products[product_index].price * selected_quantity);

    if (member_list[current_member_index].balance >= total_price) 
    {
        member_list[current_member_index].balance -= total_price;
        popmart_products[product_index].stock -= selected_quantity;

        for (int i = 0; i < selected_quantity; i++) {
            record_purchase(product_index);  // 记录每个盲盒
        }

        printf("[会员支付] 扣款成功: %d 元, 剩余余额: %d 元\n",
               total_price, member_list[current_member_index].balance);
        show_popup("支付成功,请注意下方出货口!", btn_back_to_popmartpage_cb);
    } else {
        show_popup("余额不足，请先充值！", btn_go_to_topup_page);
    }

}

void pointspay(int points_idx){
    // if (current_member_index < 0 || current_member_index >= member_count) {
    //     show_popup("请先登录会员账号！", btn_hold_page);
    //     return;
    // }

    int total_points = popmart_products[points_idx].points * selected_quantity;

    // ==== 会员用户积分支付 ====
    if (current_member_index >= 0 && current_member_index < member_count) {
        if (member_list[current_member_index].points >= total_points) {
            member_list[current_member_index].points -= total_points;
            popmart_products[points_idx].stock -= selected_quantity;

            for (int i = 0; i < selected_quantity; i++) {
                record_exchange(points_idx, popmart_products[points_idx].points);
            }

            printf("[积分支付-会员] 成功兑换: %s × %d, 消耗积分: %d, 剩余积分: %d\n",
                   popmart_products[points_idx].name,
                   selected_quantity,
                   total_points,
                   member_list[current_member_index].points);

            show_popup("积分兑换成功, 请注意下方出货口!", btn_hold_page);
        } else {
            show_popup("积分不足!", btn_hold_page);
        }
        return;
    }

    // ==== 临时用户积分支付 ====
    if (current_member_index < 0) {
        if (temp_points >= total_points) {
            temp_points -= total_points;
            popmart_products[points_idx].stock -= selected_quantity;

            for (int i = 0; i < selected_quantity; i++) {
                record_exchange(points_idx, popmart_products[points_idx].points);
            }

            printf("[积分支付-临时] 成功兑换: %s × %d, 消耗积分: %d, 剩余临时积分: %d\n",
                   popmart_products[points_idx].name,
                   selected_quantity,
                   total_points,
                   temp_points);

            show_popup("积分兑换成功, 请注意下方出货口!", btn_hold_page);
        } else {
            show_popup("临时积分不足!", btn_hold_page);
        }
        return;
    }
}


//确认预购按钮回调
static void btn_confirm_wechatpreorder_cb(lv_event_t *e)
{
    int idx = (int)(uintptr_t)lv_event_get_user_data(e);

    printf("支付完成：商品[%s] 正式出售日期: %s\n",
           popmart_products_preorder[idx].name,
           popmart_products_preorder[idx].pickup_date);
    
    // 循环记录每一个盲盒
    for (int i = 0; i < selected_quantity; i++) {
        record_preorder(idx,"2025-8-14");
    }

    // 弹出提示框，确认后回到广告界面
    show_popup("预购成功,点击确定退出!", popup_paysuccess_adsscreen);
}

//确认预购按钮回调
static void btn_confirm_aliyunpreorder_cb(lv_event_t *e)
{
    int idx = (int)(uintptr_t)lv_event_get_user_data(e);

    printf("支付完成：商品[%s] 正式出售日期: %s\n",
           popmart_products_preorder[idx].name,
           popmart_products_preorder[idx].pickup_date);
    
    // 循环记录每一个盲盒
    for (int i = 0; i < selected_quantity; i++) {
        record_preorder(idx,"2025-8-14");
    }

    // 弹出提示框，确认后回到广告界面
    show_popup("预购成功,点击确定退出!", popup_paysuccess_adsscreen);
}


// ====================== 微信预购 ======================
void wechatpreorder(int idx) {
    if (idx < 0 || idx >= 12) {
        printf("微信预购: 商品索引无效! idx=%d\n", idx);
        return;
    }

    printf("微信预购：商品[%s],价格 %d 元\n",
           popmart_products_preorder[idx].name,
           popmart_products_preorder[idx].price);

    // 这里可以弹出一个支付界面
    lv_obj_t *pay_scr = lv_obj_create(NULL);
    lv_scr_load(pay_scr);
    //加载付款二维码
    // 创建一个图片对象
    lv_obj_t *img_obj = lv_img_create(pay_scr);
    lv_img_set_src(img_obj, &wechatpaypic);
    lv_obj_align(img_obj, LV_ALIGN_TOP_MID, 0, 0);

    //背景设置
    lv_obj_set_style_bg_color(pay_scr, lv_color_hex(0x000000), 0);      // 渐变起始色（顶部，黑色）
    lv_obj_set_style_bg_grad_color(pay_scr, lv_color_hex(0x333333), 0); // 渐变结束色（底部，深灰色）
    lv_obj_set_style_bg_grad_dir(pay_scr, LV_GRAD_DIR_VER, 0);          // 渐变方向：垂直

    //设置按钮
    lv_obj_t * confirmlabel;//预购盲盒
    lv_obj_t * btn_confirm = lv_btn_create(pay_scr);
    lv_obj_align(btn_confirm, LV_ALIGN_CENTER, 270, 200);
    lv_obj_remove_flag(btn_confirm, LV_OBJ_FLAG_PRESS_LOCK);
    
    confirmlabel = lv_label_create(btn_confirm);
    lv_obj_add_style(confirmlabel,&style_chs,0);
    lv_label_set_text(confirmlabel,"确定");
    lv_obj_center(confirmlabel);
    //点击事件(模拟支付成功)
    lv_obj_add_event_cb(btn_confirm, btn_confirm_wechatpreorder_cb, LV_EVENT_CLICKED, (void*)(uintptr_t)idx);

    // 模拟支付成功
    // record_preorder(idx, "2025-08-14");
    // show_popup("预购成功，请在 2025-08-14 之前到店取货!", ad_click_mainpage_cb);
}

// ====================== 支付宝预购 ======================
void aliyunpreorder(int idx) {
    if (idx < 0 || idx >= 12) {
        printf("支付宝预购: 商品索引无效! idx=%d\n", idx);
        return;
    }

    printf("微信预购：商品[%s],价格 %d 元\n",
           popmart_products_preorder[idx].name,
           popmart_products_preorder[idx].price);

    // 这里可以弹出一个支付界面
    lv_obj_t *pay_scr = lv_obj_create(NULL);
    lv_scr_load(pay_scr);
    //加载付款二维码
    // 创建一个图片对象
    lv_obj_t *img_obj = lv_img_create(pay_scr);
    lv_img_set_src(img_obj, &wechatpaypic);
    lv_obj_align(img_obj, LV_ALIGN_TOP_MID, 0, 0);

    //背景设置
    lv_obj_set_style_bg_color(pay_scr, lv_color_hex(0x000000), 0);      // 渐变起始色（顶部，黑色）
    lv_obj_set_style_bg_grad_color(pay_scr, lv_color_hex(0x333333), 0); // 渐变结束色（底部，深灰色）
    lv_obj_set_style_bg_grad_dir(pay_scr, LV_GRAD_DIR_VER, 0);          // 渐变方向：垂直

    //设置按钮
    lv_obj_t * confirmlabel;//预购盲盒
    lv_obj_t * btn_confirm = lv_btn_create(pay_scr);
    lv_obj_align(btn_confirm, LV_ALIGN_CENTER, 270, 200);
    lv_obj_remove_flag(btn_confirm, LV_OBJ_FLAG_PRESS_LOCK);
    
    confirmlabel = lv_label_create(btn_confirm);
    lv_obj_add_style(confirmlabel,&style_chs,0);
    lv_label_set_text(confirmlabel,"确定");
    lv_obj_center(confirmlabel);
    //点击事件(模拟支付成功)
    lv_obj_add_event_cb(btn_confirm, btn_confirm_aliyunpreorder_cb, LV_EVENT_CLICKED, (void*)(uintptr_t)idx);

    // 模拟支付成功
    // record_preorder(idx, "2025-08-14");
    // show_popup("预购成功，请在 2025-08-14 之前到店取货!", ad_click_mainpage_cb);
}

// ====================== 会员卡预购 ======================
void membershippreorder(int idx) {
    if (current_member_index < 0 || current_member_index >= member_count) {
        show_popup("请先登录会员账号！", btn_hold_page);
        return;
    }

    int total_price = popmart_products_preorder[idx].price * selected_quantity;

    if (member_list[current_member_index].balance >= total_price) {
        member_list[current_member_index].balance -= total_price;

        for (int i = 0; i < selected_quantity; i++) {
            record_preorder(idx, "2025-08-14");
        }

        printf("[会员预购] 扣款成功: %d 元, 剩余余额: %d 元\n",
               total_price, member_list[current_member_index].balance);
        show_popup("预购成功，请在 2025-08-14 之前到店取货!", popup_paysuccess_adsscreen);
    } else {
        show_popup("余额不足，请先充值！", btn_hold_page);
    }
}

// ====================== 积分预购 ======================
void pointspreorder(int idx) {
    int total_points = popmart_products_preorder[idx].points * selected_quantity;

    if (current_member_index >= 0) { // 会员用户
        if (member_list[current_member_index].points >= total_points) {
            member_list[current_member_index].points -= total_points;

            for (int i = 0; i < selected_quantity; i++) {
                record_preorder(idx, "2025-08-14");
            }

            printf("[积分预购-会员] 成功兑换: %s × %d, 消耗积分: %d\n",
                   popmart_products_preorder[idx].name,
                   selected_quantity,
                   total_points);
            show_popup("积分预购成功，请在 2025-08-14 之前到店取货!", popup_paysuccess_adsscreen);
        } else {
            show_popup("积分不足!", btn_hold_page);
        }
    } else { // 临时用户
        if (temp_points >= total_points) {
            temp_points -= total_points;

            for (int i = 0; i < selected_quantity; i++) {
                record_preorder(idx, "2025-08-14");
            }

            printf("[积分预购-临时] 成功兑换: %s × %d, 消耗积分: %d\n",
                   popmart_products_preorder[idx].name,
                   selected_quantity,
                   total_points);
            show_popup("积分预购成功，请在 2025-08-14 之前到店取货!", popup_paysuccess_adsscreen);
        } else {
            show_popup("临时积分不足!", btn_hold_page);
        }
    }
}