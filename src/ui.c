#include "lvgl/lvgl.h"
#include "lvgl/demos/lv_demos.h"
#include "ui.h"
#include <stdio.h>
#include <unistd.h>
#include <stdlib.h>
#include <mosquitto.h>
#include <time.h>
#include "payment.h"
#include "membership.h"
#include "goods.h"
#include "codeverify.h"
#define LV_MEM_SIZE (2048U * 1024U)  // 64KB
/*
售卖机的ui界面以及各种事件响应事件
开发者:WanTingYik
*/

// 全局样式和图片声明
lv_style_t style_chs;
int style_chs_inited = 0;
lv_style_t style_bg; //背景图片定义
lv_style_t style_indic; //背景图片定义

//弹窗字体库变量
int style_chs_inited_msg = 0;
lv_style_t style_chs_msg;

//全局键盘变量
lv_obj_t *kb;

//轮播图片全局变量设置
int current_ad_index = 0;
lv_obj_t *ad_img_obj;
const char *ad_images[] = { 
    &popadsone,
    &popadstwo,
    &popadsthree
};

//初始化定位器
lv_timer_t *ad_timer = NULL;

//定义全局方法
int current_member_index = -1;

//正常出售图片数组排列
int buypopmart_pos[12][2] = { 
    {20,70}, {220,70}, {420,70}, {620,70}, //+50 -30
    {20,370}, {220,370}, {420,370}, {620,370},
    {20,660}, {220,660}, {420,660}, {620,660}
};

int pre_orderpopmart_pos[12][2] = { 
    {20,70}, {220,70}, {420,70}, {620,70}, //+50 -30
    {20,370}, {220,370}, {420,370}, {620,370},
    {20,660}, {220,660}, {420,660}, {620,660}
};

// 定义数量变量
int selected_quantity = 1; // 默认购买 1 个
// 定义数量显示的标签对象
lv_obj_t *quantity_label = NULL;

//未登录用户的临时积分
int temp_points = 0; // 未登录用户的临时积分

// 核心: 全局中文字体样式，仅初始化一次
void ensure_chs_style() {
    if (!style_chs_inited) 
    {
        lv_font_t *font = lv_freetype_font_create("/home/gec/lv_port_linux_sdl_gec6818/simkai.ttf",
        LV_FREETYPE_FONT_RENDER_MODE_BITMAP, 25, LV_FREETYPE_FONT_STYLE_NORMAL);
        lv_style_init(&style_chs);
        lv_style_set_text_font(&style_chs, font);
        lv_style_set_text_color(&style_chs, lv_color_white());
        style_chs_inited = 1;
    }
}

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

//弹窗事件
void ensure_chs_style_msg() {
    if (!style_chs_inited_msg) {
        lv_font_t *font = lv_freetype_font_create("/home/gec/lv_port_linux_sdl_gec6818/simkai.ttf",
            LV_FREETYPE_FONT_RENDER_MODE_BITMAP, 25, LV_FREETYPE_FONT_STYLE_NORMAL);
        lv_style_init(&style_chs_msg);
        lv_style_set_text_font(&style_chs_msg, font);
        lv_style_set_text_color(&style_chs_msg, lv_color_white());
        style_chs_inited_msg = 1;
    }
}
//弹窗事件
void show_popup(const char *msg_text, lv_event_cb_t ok_cb) {
    lv_obj_t *msg = lv_msgbox_create(NULL);
    lv_msgbox_add_title(msg, "提示");
    // lv_msgbox_add_text(msg, msg_text);

    // 添加“确定”按钮并获取指针
    lv_obj_t *btn = lv_msgbox_add_footer_button(msg, "确定");

    // 居中并设置样式
    lv_obj_center(msg);
    // lv_style_set_text_color(&style_chs, lv_color_black());
    lv_obj_t *text_label = lv_msgbox_add_text(msg, msg_text);
    lv_obj_set_style_text_color(text_label, lv_color_black(), 0);

    apply_chinese_style_to_all_labels(msg, &style_chs);

    // 给“按钮”添加点击事件，传入msg作为user_data
    lv_obj_add_event_cb(btn, ok_cb, LV_EVENT_CLICKED, msg);
}
//创建中文字库方法,递归所有label加中文style（任何msgbox、对话框也能用）。
void apply_chinese_style_to_all_labels(lv_obj_t *root, lv_style_t *style) {
    if(lv_obj_check_type(root, &lv_label_class)) {
        lv_obj_add_style(root, style, 0);
    }
    uint32_t cnt = lv_obj_get_child_cnt(root);
    for (uint32_t i = 0; i < cnt; i++) {
        apply_chinese_style_to_all_labels(lv_obj_get_child(root, i), style);
    }
}

//各项页面加载事件
static void go_to_adsplaying_screen(lv_event_t *e){ //加载页面跳转轮播界面事件
    lv_obj_t *ads_scr = lv_obj_create(NULL);
    lv_scr_load(ads_scr);
    ads_playing(ads_scr);
}
static void ad_switch_timer_cb(lv_timer_t *time){ //时间定时器回调，自动切换广告图片
    current_ad_index = (current_ad_index + 1) % 3;
    lv_img_set_src(ad_img_obj,ad_images[current_ad_index]);
}
//库存加载失败后返回界面
static void btn_back_to_popmartpage_cb(lv_event_t *e){
    lv_obj_t *msg = lv_event_get_user_data(e);
    lv_msgbox_close(msg); // 正确关闭 msgbox，包含模态遮罩销毁
    browsepopmart_page();
}
//加载界面
static void btn_back_to_membershiplog_page(lv_event_t *e){
    lv_obj_t *msg = lv_event_get_user_data(e);
    lv_msgbox_close(msg); // 正确关闭 msgbox，包含模态遮罩销毁
    membershiplog_page();
}
static void btn_back_to_membershipreg_page(lv_event_t *e){
    lv_obj_t *msg = lv_event_get_user_data(e);
    lv_msgbox_close(msg); // 正确关闭 msgbox，包含模态遮罩销毁
    membershipreg_page();
}
void btn_go_to_topup_page(lv_event_t *e){
    lv_obj_t *msg = lv_event_get_user_data(e);
    lv_msgbox_close(msg); // 正确关闭 msgbox，包含模态遮罩销毁
    lv_event_code_t code = lv_event_get_code(e);
    if(code == LV_EVENT_CLICKED) 
    {
        lv_obj_clean(lv_scr_act());
        member_topup(lv_scr_act());
        LV_LOG_USER("------topup-----");
    }
}
void btn_hold_page(lv_event_t *e){
    lv_obj_t *msg = lv_event_get_user_data(e);
    lv_msgbox_close(msg); // 正确关闭 msgbox，包含模态遮罩销毁
}
void btn_go_to_main_page(lv_event_t *e){
    lv_obj_t *msg = lv_event_get_user_data(e);
    lv_msgbox_close(msg); // 正确关闭 msgbox，包含模态遮罩销毁
    main_page();
}

void btn_go_to_adplaying(lv_event_t *e){
    lv_obj_t *msg = lv_event_get_user_data(e);
    lv_msgbox_close(msg); // 正确关闭 msgbox，包含模态遮罩销毁
    
}
//盲盒回收事件
static void btn_recyclebox_cb(lv_event_t *e){
    bilndboxrecycle_page();
}

//充值点击事件
static void recharge_confirm_cb(lv_event_t *e) {
    lv_obj_t *ta_amount = lv_event_get_user_data(e);
    const char *amount_str = lv_textarea_get_text(ta_amount);
    int amount = atoi(amount_str);

    if (amount <= 0) {
        show_popup("请输入有效的金额！", btn_hold_page);
        return;
    }

    
    if (current_member_index >= 0 && current_member_index < member_count) {
        member_list[current_member_index].balance += amount;
        int new_balance = member_list[current_member_index].balance;
        printf("[会员系统] 充值成功: %d 元, 当前余额: %d 元\n",
            amount, new_balance);
    }

    show_popup("充值成功！", btn_go_to_main_page);
}


//登录/注册点击事件
//发送验证码事件
static void btn_register_cb(lv_event_t *e)
{
    vip_form_t *form = lv_event_get_user_data(e);
    const char *input_code = lv_textarea_get_text(form->ta_vipcode);//将输入的验证码传入结构体储存
    const char *phone = lv_textarea_get_text(form->ta_vipuser);//将输入的电话号码传入结构体储存

    // 先检查手机号是否已注册
    if (is_phone_registered(phone)) {
        show_popup("该手机号已注册，请输入新的手机号！", btn_back_to_membershipreg_page);
        return;
    }

    // 验证验证码
    if (strcmp(input_code, received_code) == 0) {
        printf("[终端] 验证成功，注册完成！\n");
        add_member(phone); // 保存手机号到会员列表
        show_popup("注册成功,点击确定返回登录界面!", btn_back_to_membershiplog_page);
    } else {
        printf("------------验证码错误，请重试!-----------\n");
        show_popup("验证码错误，请重试！", btn_back_to_membershipreg_page);
    }
} 
// 点击 “发送验证码” 按钮回调
static void btn_sendcode_cb(lv_event_t *e)
{
    lv_obj_t *ta_user = lv_event_get_user_data(e);
    const char *phonenumber = lv_textarea_get_text(ta_user);
    show_popup("验证码已发送,请注意手机短信!", btn_hold_page);
    mosquitto_publish(mosq, NULL, TOPIC_REQ, strlen(phonenumber), phonenumber, 0, false);
    printf("[终端] 已发送手机号: %s\n", phonenumber);
}
//点击登录按钮回调
static void btn_login_cb(lv_event_t *e){
    lv_obj_t *ta_user = lv_event_get_user_data(e);
    const char *phone = lv_textarea_get_text(ta_user);

    if (is_phone_registered(phone)) {
        current_member_index = find_member_index_by_phone(phone);
        if (current_member_index >= 0) {
            printf("[终端] 登录成功: %s (index=%d, 当前余额: %d)\n",
                   phone, current_member_index,
                   member_list[current_member_index].balance);
            show_popup("登录成功，跳转到充值界面！", btn_go_to_topup_page);
        } else {
            show_popup("登录失败，会员数据错误！", btn_hold_page);
        }
    } else {
        show_popup("该手机号未注册，请先注册！", btn_hold_page);
    }
}
//点击返回按钮回调
static void event_return_confirm(lv_event_t *e){
    membershipchoice_page();
}

//购买界面增加购买数量功能
static void btn_increase_cb(lv_event_t *e) {
    int idx = (int)(uintptr_t)lv_event_get_user_data(e); // 从事件取商品索引
    if (selected_quantity < popmart_products[idx].stock) { // 不超过库存
        selected_quantity++;
        lv_label_set_text_fmt(quantity_label, "%d", selected_quantity);
    } else {
        show_popup("已达到最大库存数量！", btn_hold_page);
        
    }
}
//购买界面减少购买数量功能
static void btn_decrease_cb(lv_event_t *e) {
    if (selected_quantity > 1) {
        selected_quantity--;
        lv_label_set_text_fmt(quantity_label, "%d", selected_quantity);
    }
}


//各项点击事件
void ad_click_mainpage_cb(lv_event_t *e) { //点击后直接进入主页
    LV_LOG_USER("进入广告点击回调");
    main_page();
}
static void btn_buypopmart_cb(lv_event_t *e) { //点击后直接跳转到下一界面
    browsepopmart_page();
}
static void btn_preorderpopmart_cb(lv_event_t *e) { //点击后直接跳转到下一界面
    preorderbox_page();
}
static void btn_loginregister_cb(lv_event_t *e){ //点击后直接跳转到下一界面
    membershipchoice_page();
}
static void btn_event_register(lv_event_t *e){
    membershipreg_page();
}
static void btn_event_login(lv_event_t *e){
    membershiplog_page();
}
void event_popmartbuy_select(lv_event_t *e) { //点击商品图片后传参给下一个界面(固定写法)
    int idx = (int)(uintptr_t)lv_event_get_user_data(e);
    buypopmart_page(idx);
}
void event_popmartpreorder_select(lv_event_t *e) { //点击商品图片后传参给下一个界面(固定写法)
    int idx = (int)(uintptr_t)lv_event_get_user_data(e);
    preorderpopmart_page(idx);
}
static void btn_wechatpay_cb(lv_event_t *e){
    int idx = (int)(uintptr_t)lv_event_get_user_data(e);
    wechatpay(idx);
}
static void btn_aliyunpay_cb(lv_event_t *e) {
    int idx = (int)(uintptr_t)lv_event_get_user_data(e);
    aliyunpay(idx);
}
static void btn_membershippay_cb(lv_event_t *e) {
    int idx = (int)(uintptr_t)lv_event_get_user_data(e);
    membershippay(idx);
}
static void btn_pointsexchange_cb(lv_event_t *e){
    int idx = (int)(uintptr_t)lv_event_get_user_data(e);
    pointspay(idx);
}

//预购点击事件
static void btn_wechatpreorder_cb(lv_event_t *e){
    int idx = (int)(uintptr_t)lv_event_get_user_data(e);
    wechatpreorder(idx);
}
static void btn_aliyunpreorder_cb(lv_event_t *e) {
    int idx = (int)(uintptr_t)lv_event_get_user_data(e);
    aliyunpreorder(idx);
}
static void btn_membershippreorder_cb(lv_event_t *e) {
    int idx = (int)(uintptr_t)lv_event_get_user_data(e);
    membershippreorder(idx);
}
static void btn_pointsexchangepreorder_cb(lv_event_t *e){
    int idx = (int)(uintptr_t)lv_event_get_user_data(e);
    pointspreorder(idx);
}



// 回收确认回调
static void recycle_confirm_cb(lv_event_t *e) {
    lv_obj_t *ta_name = lv_event_get_user_data(e);
    const char *box_name = lv_textarea_get_text(ta_name);

    if (strlen(box_name) == 0) {
        show_popup("请输入盲盒名称！", btn_hold_page);
        return;
    }
    recycle_box(box_name); // 调用逻辑判断函数


}


//加载界面
void loadingscreen()
{
    printf("---------------已开机，正在加载中.......---------------\n");
    //初始化界面
    lv_obj_t *new_scr = lv_obj_create(NULL);
    lv_scr_load(new_scr);

    //背景图
    lv_obj_t * loadingbg = lv_img_create(new_scr);
    lv_img_set_src(loadingbg, &popmartloading);
    lv_obj_center(loadingbg);

    //加载字体
    // 1.创建中文字体
    lv_font_t *font = lv_freetype_font_create("/home/gec/lv_port_linux_sdl_gec6818/simkai.ttf",
                                            LV_FREETYPE_FONT_RENDER_MODE_BITMAP,
                                            30,
                                            LV_FREETYPE_FONT_STYLE_NORMAL);

    // 1. 创建字体样式
    lv_style_init(&style_chs);
    lv_style_set_text_font(&style_chs, font);
    lv_style_set_text_color(&style_chs, lv_color_white());
    lv_style_set_text_align(&style_chs, LV_TEXT_ALIGN_CENTER);

    // // 2. 创建售卖机文字 
    lv_obj_t *label_title = lv_label_create(lv_scr_act());
    lv_obj_add_style(label_title, &style_chs, 0);
    lv_label_set_text(label_title, "欢迎光临泡泡玛特售卖机");
    lv_obj_align(label_title, LV_ALIGN_TOP_MID, 0, 60);

    // 3. 创建 “正在加载，请稍候...”
    lv_obj_t *label_load = lv_label_create(lv_scr_act());
    lv_obj_add_style(label_load, &style_chs, 0);
    lv_label_set_text(label_load, "正在加载，请稍候...");
    lv_obj_align(label_load, LV_ALIGN_BOTTOM_MID, 0, -30);
    
    // //标明广告
    lv_obj_t *label_ads = lv_label_create(lv_scr_act());
    lv_obj_add_style(label_ads,&style_chs,0);
    lv_label_set_text(label_ads,"祝您购物愉快!");
    lv_obj_align(label_ads, LV_ALIGN_OUT_BOTTOM_RIGHT, 600, 450);

    // //进行进度条的位置以及大小设置
    lv_style_init(&style_bg);
    lv_style_set_border_color(&style_bg, lv_palette_main(LV_PALETTE_BLUE_GREY));
    lv_style_set_border_width(&style_bg, 2);
    lv_style_set_pad_all(&style_bg, 6); /*To make the indicator smaller*/
    lv_style_set_radius(&style_bg, 6);
    lv_style_set_anim_duration(&style_bg, 1000);//设置进度条的加载满的时间

    lv_style_init(&style_indic);
    lv_style_set_bg_opa(&style_indic, LV_OPA_COVER);
    lv_style_set_bg_color(&style_indic, lv_palette_main(LV_PALETTE_BLUE));
    lv_style_set_radius(&style_indic, 3);

    lv_obj_t * bar = lv_bar_create(lv_screen_active());
    lv_obj_remove_style_all(bar);  /*To have a clean start*/
    lv_obj_add_style(bar, &style_bg, 0);
    lv_obj_add_style(bar, &style_indic, LV_PART_INDICATOR);

    lv_obj_set_size(bar, 300, 20);
    lv_obj_set_pos(bar,250,450);
    lv_bar_set_value(bar, 100, LV_ANIM_ON);
    lv_timer_t *t = lv_timer_create(go_to_adsplaying_screen, 2000, NULL);
    lv_timer_set_repeat_count(t, 1);

}

//广告轮播界面(继承loading界面中的内存,不会造成资源浪费和内存溢出)
void ads_playing(lv_obj_t *parent)
{
    //创建图片对象
    ad_img_obj = lv_img_create(parent);
    lv_img_set_src(ad_img_obj,ad_images[0]);
    lv_obj_center(ad_img_obj);

    //3s切换一次
    // 如果还没有定时器，则创建
    if (ad_timer == NULL) {
        ad_timer = lv_timer_create(ad_switch_timer_cb, 3000, NULL);
    } else {
        lv_timer_resume(ad_timer); // 重新启用定时器
    }

    //点击屏幕事件
    lv_obj_add_event_cb(parent,ad_click_mainpage_cb,LV_EVENT_CLICKED,NULL);
    printf("----------------进入轮播界面-----------------\n");
    
}

//主页面
void main_page()
{
    LV_LOG_USER("进入 main_page()");
    //初始化界面
    lv_obj_t *main_scr = lv_obj_create(NULL);
    lv_scr_load_anim(main_scr, LV_SCR_LOAD_ANIM_MOVE_LEFT, 500, 0, false);
    lv_scr_load(main_scr);
    ensure_chs_style();

    //背景图
    lv_obj_t * main_bg = lv_img_create(main_scr);
    lv_img_set_src(main_bg, &poppageone);
    lv_obj_center(main_bg);

    //创建三个选择按钮
    //正常购买盲盒
    lv_obj_t * buylabel;//正常购买盲盒
    lv_obj_t * btn_buy = lv_btn_create(main_scr);
    lv_obj_align(btn_buy, LV_ALIGN_CENTER, -270, 200);
    lv_obj_remove_flag(btn_buy, LV_OBJ_FLAG_PRESS_LOCK);
    buylabel = lv_label_create(btn_buy);
    lv_obj_add_style(buylabel,&style_chs,0);
    lv_label_set_text(buylabel,"购买盲盒");
    lv_obj_center(buylabel);
    //点击事件
    lv_obj_add_event_cb(btn_buy, btn_buypopmart_cb, LV_EVENT_CLICKED, NULL);

    //设置预购盲盒按钮
    lv_obj_t * preoderlabel;//预购盲盒
    lv_obj_t * btn_preoder = lv_btn_create(main_scr);
    lv_obj_add_event_cb(btn_preoder, preoderlabel, LV_EVENT_ALL, NULL);
    lv_obj_align(btn_preoder, LV_ALIGN_CENTER, 270, 200);
    lv_obj_remove_flag(btn_preoder, LV_OBJ_FLAG_PRESS_LOCK);
    
    preoderlabel = lv_label_create(btn_preoder);
    lv_obj_add_style(preoderlabel,&style_chs,0);
    lv_label_set_text(preoderlabel,"预购盲盒");
    lv_obj_center(preoderlabel);
    //预购盲盒点击事件
    lv_obj_add_event_cb(btn_preoder, btn_preorderpopmart_cb, LV_EVENT_CLICKED, NULL);

    //设置盲盒回收按钮
    lv_obj_t * recyclelabel;//盲盒回收
    lv_obj_t * btn_recycle = lv_btn_create(main_scr);
    lv_obj_add_event_cb(btn_recycle, recyclelabel, LV_EVENT_ALL, NULL);
    lv_obj_align(btn_recycle, LV_ALIGN_CENTER, 0, 120);
    lv_obj_remove_flag(btn_recycle, LV_OBJ_FLAG_PRESS_LOCK);
    
    recyclelabel = lv_label_create(btn_recycle);
    lv_obj_add_style(recyclelabel,&style_chs,0);
    lv_label_set_text(recyclelabel,"盲盒回收");
    lv_obj_center(recyclelabel);
    //点击事件
    lv_obj_add_event_cb(btn_recycle, btn_recyclebox_cb, LV_EVENT_CLICKED, NULL);

    //设置会员充值按钮
    lv_obj_t * memberlabel;//会员充值
    lv_obj_t * btn_member = lv_btn_create(main_scr);
    lv_obj_add_event_cb(btn_member, memberlabel, LV_EVENT_ALL, NULL);
    lv_obj_align(btn_member, LV_ALIGN_CENTER, 0, 200);
    lv_obj_remove_flag(btn_member, LV_OBJ_FLAG_PRESS_LOCK);
    
    memberlabel = lv_label_create(btn_member);
    lv_obj_add_style(memberlabel,&style_chs,0);
    lv_label_set_text(memberlabel,"会员充值");
    lv_obj_center(memberlabel);
    //点击事件
    lv_obj_add_event_cb(btn_member, btn_loginregister_cb, LV_EVENT_CLICKED, NULL);
    printf("------------------已进入首页!------------------\n");

}

void browsepopmart_page()
{
    //初始化界面
    lv_obj_t *browse_scr = lv_obj_create(NULL);
    lv_scr_load_anim(browse_scr, LV_SCR_LOAD_ANIM_MOVE_LEFT, 500, 0, false);
    lv_scr_load(browse_scr);
    //初始化字体库
    ensure_chs_style();

    //背景设置
    lv_obj_set_style_bg_color(browse_scr, lv_color_hex(0x000000), 0);      // 渐变起始色（顶部，黑色）
    lv_obj_set_style_bg_grad_color(browse_scr, lv_color_hex(0x333333), 0); // 渐变结束色（底部，深灰色）
    lv_obj_set_style_bg_grad_dir(browse_scr, LV_GRAD_DIR_VER, 0);          // 渐变方向：垂直

    //顶部居中位置设置欢迎文字
    lv_obj_t *label_title = lv_label_create(browse_scr);
    lv_obj_add_style(label_title, &style_chs, 0);
    lv_label_set_text(label_title, "商品预览");
    lv_obj_align(label_title, LV_ALIGN_TOP_MID, 0, 0);
    lv_obj_t *label2_title = lv_label_create(browse_scr);
    lv_obj_add_style(label2_title, &style_chs, 0);
    lv_label_set_text(label2_title, "点击商品了解价格等详情信息");
    lv_obj_align(label2_title, LV_ALIGN_TOP_MID, 0, 30);

    //右上角设置返回按钮
    lv_obj_t * backlabel;//返回
    lv_obj_t * btn_back = lv_btn_create(browse_scr);
    lv_obj_add_event_cb(btn_back, backlabel, LV_EVENT_ALL, NULL);
    lv_obj_align(btn_back, LV_ALIGN_TOP_RIGHT, 0, 0);
    lv_obj_remove_flag(btn_back, LV_OBJ_FLAG_PRESS_LOCK);
    
    backlabel = lv_label_create(btn_back);
    lv_obj_add_style(backlabel,&style_chs,0);
    lv_label_set_text(backlabel,"返回");
    lv_obj_center(backlabel);

    lv_obj_add_event_cb(btn_back, ad_click_mainpage_cb,LV_EVENT_CLICKED, NULL);

    //调用goods.c方法，直接加载后面的页面
    goods_display_all(browse_scr);
    printf("------------------------进入购买界面!-----------------------\n");
}

//购买对应的商品详情界面(继承浏览界面的内存)
void buypopmart_page(int idx)
{
    selected_quantity = 1; // 每次进入重置为 1
    //初始化界面
    lv_obj_t *buy_scr = lv_obj_create(NULL);
    lv_scr_load_anim(buy_scr, LV_SCR_LOAD_ANIM_MOVE_LEFT, 500, 0, false);
    lv_scr_load(buy_scr);
    ensure_chs_style();

    //背景设置
    lv_obj_set_style_bg_color(buy_scr, lv_color_hex(0x000000), 0);      // 渐变起始色（顶部，黑色）
    lv_obj_set_style_bg_grad_color(buy_scr, lv_color_hex(0x333333), 0); // 渐变结束色（底部，深灰色）
    lv_obj_set_style_bg_grad_dir(buy_scr, LV_GRAD_DIR_VER, 0);          // 渐变方向：垂直

    // 显示商品图片
    lv_obj_t *img = lv_img_create(buy_scr);
    lv_img_set_src(img, popmart_products[idx].img_src);
    lv_obj_align(img, LV_ALIGN_TOP_MID, 0, 50);

    // 商品名字
    lv_obj_t *name_label = lv_label_create(buy_scr);
    lv_obj_add_style(name_label, &style_chs, 0);
    lv_label_set_text_fmt(name_label, "%s", popmart_products[idx].name);
    lv_obj_align(name_label, LV_ALIGN_TOP_MID, 0, 10);

    // 显示价格
    lv_obj_t *price_label = lv_label_create(buy_scr);
    lv_obj_add_style(price_label, &style_chs, 0);
    lv_label_set_text_fmt(price_label, "价格: %d 元", popmart_products[idx].price);
    lv_obj_align(price_label, LV_ALIGN_BOTTOM_MID, 0, -180);

    //显示积分
    lv_obj_t *points_label = lv_label_create(buy_scr);
    lv_obj_add_style(points_label, &style_chs, 0);
    lv_label_set_text_fmt(points_label, "兑换所需积分: %d", popmart_products[idx].points);
    lv_obj_align(points_label, LV_ALIGN_BOTTOM_MID, 0, -150);

    // 显示库存
    lv_obj_t *stock_label = lv_label_create(buy_scr);
    lv_obj_add_style(stock_label, &style_chs, 0);
    lv_label_set_text_fmt(stock_label, "库存: %d个", popmart_products[idx].stock);
    lv_obj_align(stock_label, LV_ALIGN_BOTTOM_MID, 0, -120);

    // 显示数量选择
    lv_obj_t *qty_title = lv_label_create(buy_scr);
    lv_obj_add_style(qty_title, &style_chs, 0);
    lv_label_set_text(qty_title, "选择预购数量:");
    lv_obj_align(qty_title, LV_ALIGN_BOTTOM_MID, 0, -90);

    // 减号按钮
    lv_obj_t *btn_minus = lv_btn_create(buy_scr);
    lv_obj_set_size(btn_minus, 40, 40);
    lv_obj_align(btn_minus, LV_ALIGN_BOTTOM_MID, -80, -40);
    lv_obj_t *minus_label = lv_label_create(btn_minus);
    lv_label_set_text(minus_label, "-");
    lv_obj_center(minus_label);
    lv_obj_add_event_cb(btn_minus, btn_decrease_cb, LV_EVENT_CLICKED, NULL);

    // 数量显示
    quantity_label = lv_label_create(buy_scr);
    lv_obj_add_style(quantity_label, &style_chs, 0);
    lv_label_set_text_fmt(quantity_label, "%d", selected_quantity);
    lv_obj_align(quantity_label, LV_ALIGN_BOTTOM_MID, 0, -40);

    // 加号按钮
    lv_obj_t *btn_plus = lv_btn_create(buy_scr);
    lv_obj_set_size(btn_plus, 40, 40);
    lv_obj_align(btn_plus, LV_ALIGN_BOTTOM_MID, 80, -40);
    lv_obj_t *plus_label = lv_label_create(btn_plus);
    lv_label_set_text(plus_label, "+");
    lv_obj_center(plus_label);
    lv_obj_add_event_cb(btn_plus, btn_increase_cb, LV_EVENT_CLICKED, (void*)(uintptr_t)idx);

    //定义四个按钮(购买方式)
    lv_obj_t * wechatlabel;//微信支付
    lv_obj_t * btn_wechatpay = lv_btn_create(buy_scr);
    lv_obj_align(btn_wechatpay, LV_ALIGN_CENTER, -240, 120);
    lv_obj_remove_flag(btn_wechatpay, LV_OBJ_FLAG_PRESS_LOCK);
    wechatlabel = lv_label_create(btn_wechatpay);
    lv_obj_add_style(wechatlabel,&style_chs,0);
    lv_label_set_text(wechatlabel,"微信支付");
    lv_obj_center(wechatlabel);
    //点击事件
    lv_obj_add_event_cb(btn_wechatpay, btn_wechatpay_cb, LV_EVENT_CLICKED, (void*)(uintptr_t)idx);

    //设置支付宝支付按钮
    lv_obj_t * alipaylabel;//支付宝支付
    lv_obj_t * btn_alipay = lv_btn_create(buy_scr);
    lv_obj_add_event_cb(btn_alipay, alipaylabel, LV_EVENT_ALL, NULL);
    lv_obj_align(btn_alipay, LV_ALIGN_CENTER, 240, 120);
    lv_obj_remove_flag(btn_alipay, LV_OBJ_FLAG_PRESS_LOCK);
    
    alipaylabel = lv_label_create(btn_alipay);
    lv_obj_add_style(alipaylabel,&style_chs,0);
    lv_label_set_text(alipaylabel,"支付宝支付");
    lv_obj_center(alipaylabel);
    //点击事件
    lv_obj_add_event_cb(btn_alipay, btn_aliyunpay_cb, LV_EVENT_CLICKED, (void*)(uintptr_t)idx);

    //设置会员卡支付按钮
    lv_obj_t * membershippaylabel;//会员卡支付
    lv_obj_t * btn_membershippay = lv_btn_create(buy_scr);
    lv_obj_add_event_cb(btn_membershippay, membershippaylabel, LV_EVENT_ALL, NULL);
    lv_obj_align(btn_membershippay, LV_ALIGN_CENTER, -240, 200);
    lv_obj_remove_flag(btn_membershippay, LV_OBJ_FLAG_PRESS_LOCK);
    
    membershippaylabel = lv_label_create(btn_membershippay);
    lv_obj_add_style(membershippaylabel,&style_chs,0);
    lv_label_set_text(membershippaylabel,"会员卡支付");
    lv_obj_center(membershippaylabel);
    //点击事件
    lv_obj_add_event_cb(btn_membershippay, btn_membershippay_cb, LV_EVENT_CLICKED, (void*)(uintptr_t)idx);
    //btn_membershipbuy_cb
    //设置积分兑换商品
    lv_obj_t * pointsexchangelabel;//盲盒回收
    lv_obj_t * btn_pointexchange = lv_btn_create(buy_scr);
    lv_obj_add_event_cb(btn_pointexchange, pointsexchangelabel, LV_EVENT_ALL, NULL);
    lv_obj_align(btn_pointexchange, LV_ALIGN_CENTER, 240, 200);
    lv_obj_remove_flag(btn_pointexchange, LV_OBJ_FLAG_PRESS_LOCK);

    pointsexchangelabel = lv_label_create(btn_pointexchange);
    lv_obj_add_style(pointsexchangelabel,&style_chs,0);
    lv_label_set_text(pointsexchangelabel,"积分兑换");
    lv_obj_center(pointsexchangelabel);
    //点击事件
    lv_obj_add_event_cb(btn_pointexchange, btn_pointsexchange_cb, LV_EVENT_CLICKED, (void*)(uintptr_t)idx);

    //返回上一级页面
    lv_obj_t * backlabel;//盲盒回收
    lv_obj_t * btn_back = lv_btn_create(buy_scr);
    lv_obj_add_event_cb(btn_back, backlabel, LV_EVENT_ALL, NULL);
    lv_obj_align(btn_back, LV_ALIGN_TOP_RIGHT, 0, 0);
    lv_obj_remove_flag(btn_back, LV_OBJ_FLAG_PRESS_LOCK);

    backlabel = lv_label_create(btn_back);
    lv_obj_add_style(backlabel,&style_chs,0);
    lv_label_set_text(backlabel,"返回");
    lv_obj_center(backlabel);
    //点击事件
    lv_obj_add_event_cb(btn_back, btn_buypopmart_cb, LV_EVENT_CLICKED, (void*)(uintptr_t)idx);
}

//会员充值选择(登录还是注册)
void membershipchoice_page(){

    //初始化界面
    lv_obj_t *membershipchoice_scr = lv_obj_create(NULL);
    lv_scr_load_anim(membershipchoice_scr, LV_SCR_LOAD_ANIM_MOVE_LEFT, 500, 0, false);
    lv_scr_load(membershipchoice_scr);
    
    //初始化字体库
    ensure_chs_style();

    //背景图
    lv_obj_t * main_bg = lv_img_create(membershipchoice_scr);
    lv_img_set_src(main_bg, &poppagetwo);
    lv_obj_center(main_bg);

    //创建登录按钮以及登录文字
    lv_obj_t * loginlabel;
    lv_obj_t * registerlabel;
    lv_obj_t * btn1 = lv_btn_create(membershipchoice_scr);
    lv_obj_add_event_cb(btn1, btn_event_login, LV_EVENT_CLICKED, NULL);
    lv_obj_align(btn1, LV_ALIGN_CENTER, -200, 100);
    lv_obj_remove_flag(btn1, LV_OBJ_FLAG_PRESS_LOCK);

    loginlabel = lv_label_create(btn1);
    lv_obj_add_style(loginlabel,&style_chs,0);
    lv_label_set_text(loginlabel,"登录");
    lv_obj_center(loginlabel);

    //设置注册按钮
    lv_obj_t * btn2 = lv_btn_create(membershipchoice_scr);
    lv_obj_add_event_cb(btn2, btn_event_register, LV_EVENT_CLICKED, NULL);
    lv_obj_align(btn2, LV_ALIGN_CENTER, 200, 100);
    lv_obj_remove_flag(btn2, LV_OBJ_FLAG_PRESS_LOCK);
    
    registerlabel = lv_label_create(btn2);
    lv_obj_add_style(registerlabel,&style_chs,0);
    lv_label_set_text(registerlabel,"注册");
    lv_obj_center(registerlabel);
    printf("--------------loginregisterscreen---------------\n");

}

//会员登录界面
void membershiplog_page(){
    //初始化界面
    lv_obj_t *membershiplog_scr = lv_obj_create(NULL);
    lv_scr_load_anim(membershiplog_scr, LV_SCR_LOAD_ANIM_MOVE_LEFT, 500, 0, false);
    lv_scr_load(membershiplog_scr);
    
    //初始化字体库
    ensure_chs_style();

    //背景图
    lv_obj_t * main_bg = lv_img_create(membershiplog_scr);
    lv_img_set_src(main_bg, &poppagethree);
    lv_obj_center(main_bg);

    //输入框的定义以及按钮的定义
    lv_obj_t *label_user = lv_label_create(membershiplog_scr);
    lv_obj_add_style(label_user, &style_chs, 0);
    lv_label_set_text(label_user, "手机号：");
    lv_obj_align(label_user, LV_ALIGN_CENTER, -120, -170);
    //注册账号输入框定义
    lv_obj_t *ta_user = lv_textarea_create(membershiplog_scr);
    lv_obj_set_width(ta_user, 200);
    lv_obj_set_height(ta_user,45);
    lv_obj_align_to(ta_user, label_user, LV_ALIGN_OUT_RIGHT_MID, 10, 0);

    // 5. 确认登录按钮
    lv_obj_t *btn_log = lv_btn_create(membershiplog_scr);
    lv_obj_align(btn_log, LV_ALIGN_CENTER, -50, -30);
    lv_obj_t *label_btn = lv_label_create(btn_log);
    // 确认登录文字
    lv_obj_add_style(label_btn, &style_chs, 0);
    lv_label_set_text(label_btn, "登录");
    lv_obj_center(label_btn);
    lv_obj_add_event_cb(btn_log, btn_login_cb, LV_EVENT_CLICKED, ta_user);
    //创建返回登录注册界面
    lv_obj_t *btn_backpage = lv_btn_create(membershiplog_scr);
    lv_obj_align(btn_backpage, LV_ALIGN_CENTER, 100, -30);
    lv_obj_t *label2_btn = lv_label_create(btn_backpage);
    //创建返回登录注册界面文字
    lv_obj_add_style(label2_btn, &style_chs, 0);
    lv_label_set_text(label2_btn, "返回");
    lv_obj_center(label2_btn);
    //返回按钮事件
    lv_obj_add_event_cb(btn_backpage, event_return_confirm, LV_EVENT_CLICKED, NULL);
    //创建注册界面键盘以及键盘事件
    lv_obj_add_event_cb(ta_user, textarea_event_cb, LV_EVENT_ALL, NULL);

}

//会员注册界面
void membershipreg_page(){
    //初始化界面
    lv_obj_t *membershipreg_scr = lv_obj_create(NULL);
    lv_scr_load_anim(membershipreg_scr, LV_SCR_LOAD_ANIM_MOVE_LEFT, 500, 0, false);
    lv_scr_load(membershipreg_scr);
    
    //初始化字体库
    ensure_chs_style();

    //背景图
    lv_obj_t * main_bg = lv_img_create(membershipreg_scr);
    lv_img_set_src(main_bg, &poppagefour);
    lv_obj_center(main_bg);

    //输入框的定义以及按钮的定义
    lv_obj_t *label_user = lv_label_create(membershipreg_scr);
    lv_obj_add_style(label_user, &style_chs, 0);
    lv_label_set_text(label_user, "手机号：");
    lv_obj_align(label_user, LV_ALIGN_CENTER, -120, -170);
    //注册账号输入框定义
    lv_obj_t *ta_user = lv_textarea_create(membershipreg_scr);
    lv_obj_set_width(ta_user, 200);
    lv_obj_set_height(ta_user,45);
    lv_obj_align_to(ta_user, label_user, LV_ALIGN_OUT_RIGHT_MID, 10, 0);
    // 4. 密码
    lv_obj_t *label_pass = lv_label_create(membershipreg_scr);
    lv_obj_add_style(label_pass, &style_chs, 0);
    lv_label_set_text(label_pass, "验证码：");
    lv_obj_align(label_pass, LV_ALIGN_CENTER, -120, -100);
    //注册密码输入框的定义
    lv_obj_t *ta_pass = lv_textarea_create(membershipreg_scr);
    lv_obj_set_width(ta_pass, 200);
    lv_obj_set_height(ta_pass,45);
    lv_obj_align_to(ta_pass, label_pass, LV_ALIGN_OUT_RIGHT_MID, 10, 0);

    //分配用户和验证码的内存
    vip_form_t *form = malloc(sizeof(vip_form_t));
    form->ta_vipuser = ta_user;
    form->ta_vipcode = ta_pass;

    // 5. 确认注册按钮
    lv_obj_t *btn_reg = lv_btn_create(membershipreg_scr);
    lv_obj_align(btn_reg, LV_ALIGN_CENTER, -50, -30);
    lv_obj_t *label_btn = lv_label_create(btn_reg);
    // 确认注册文字
    lv_obj_add_style(label_btn, &style_chs, 0);
    lv_label_set_text(label_btn, "注册");
    lv_obj_center(label_btn);
    lv_obj_add_event_cb(btn_reg, btn_register_cb, LV_EVENT_CLICKED, form);
    //创建返回登录注册界面
    lv_obj_t *btn_sendcode = lv_btn_create(membershipreg_scr);
    lv_obj_align(btn_sendcode, LV_ALIGN_CENTER, 100, -30);
    lv_obj_t *label2_btn = lv_label_create(btn_sendcode);
    //创建返回登录注册界面文字
    lv_obj_add_style(label2_btn, &style_chs, 0);
    lv_label_set_text(label2_btn, "发送验证码");
    lv_obj_center(label2_btn);

    //发送验证码按钮事件
    lv_obj_add_event_cb(btn_sendcode, btn_sendcode_cb, LV_EVENT_CLICKED, ta_user);
    //创建注册界面键盘以及键盘事件
    // lv_textarea_set_password_mode(ta_pass, true);
    lv_obj_add_event_cb(ta_pass, textarea_event_cb, LV_EVENT_ALL, NULL);
    lv_obj_add_event_cb(ta_user, textarea_event_cb, LV_EVENT_ALL, NULL);

}
//会员充值界面
void member_topup(lv_obj_t *parent){
    ensure_chs_style();

    //背景图
    lv_obj_t * main_bg = lv_img_create(parent);
    lv_img_set_src(main_bg, &poppagefive);
    lv_obj_center(main_bg);

    lv_obj_t *label_title = lv_label_create(parent);
    lv_obj_add_style(label_title, &style_chs, 0);
    lv_label_set_text(label_title, "会员充值");
    lv_obj_align(label_title, LV_ALIGN_TOP_MID, 0, 20);

    lv_obj_t *label_amount = lv_label_create(parent);
    lv_obj_add_style(label_amount, &style_chs, 0);
    lv_label_set_text(label_amount, "请输入充值金额:");
    lv_obj_align(label_amount, LV_ALIGN_TOP_MID, 0, 0);

    lv_obj_t *ta_amount = lv_textarea_create(parent);
    lv_obj_set_width(ta_amount, 200);
    lv_obj_set_height(ta_amount, 45);
    lv_obj_align(ta_amount, LV_ALIGN_CENTER, 0, -120);
    lv_textarea_set_accepted_chars(ta_amount, "0123456789");

    lv_obj_t *btn_ok = lv_btn_create(parent);
    lv_obj_align(btn_ok, LV_ALIGN_CENTER, 0, -60);
    lv_obj_t *label_ok = lv_label_create(btn_ok);
    lv_obj_add_style(label_ok, &style_chs, 0);
    lv_label_set_text(label_ok, "确认充值");
    lv_obj_center(label_ok);

    //键盘
    //注册账号输入框定义
    lv_obj_add_event_cb(ta_amount, textarea_event_cb, LV_EVENT_ALL, NULL);
    //确定充值点击事件
    lv_obj_add_event_cb(btn_ok, recharge_confirm_cb, LV_EVENT_CLICKED, ta_amount);
}

//盲盒回收界面
void bilndboxrecycle_page(){
    //初始化界面
    lv_obj_t *bilndboxrecycle_scr = lv_obj_create(NULL);
    // lv_scr_load_anim(bilndboxrecycle_scr, LV_SCR_LOAD_ANIM_MOVE_LEFT, 500, 0, false);
    lv_scr_load(bilndboxrecycle_scr);
    
    //初始化字体库
    ensure_chs_style();

    //背景图
    lv_obj_t * main_bg = lv_img_create(bilndboxrecycle_scr);
    lv_img_set_src(main_bg, &poppageone);
    lv_obj_center(main_bg);

     // 标题
    lv_obj_t *label_title = lv_label_create(bilndboxrecycle_scr);
    lv_obj_add_style(label_title, &style_chs, 0);
    lv_label_set_text(label_title, "盲盒回收");
    lv_obj_align(label_title, LV_ALIGN_TOP_MID, 0, 80);

    // 输入提示
    lv_obj_t *label_info = lv_label_create(bilndboxrecycle_scr);
    lv_obj_add_style(label_info, &style_chs, 0);
    lv_label_set_text(label_info, "请输入已购买的盲盒名称:");
    lv_obj_align(label_info, LV_ALIGN_CENTER, 0, -80);

    // 输入框
    lv_obj_t *ta_name = lv_textarea_create(bilndboxrecycle_scr);
    lv_obj_set_width(ta_name, 200);
    lv_obj_set_height(ta_name, 45);
    lv_obj_align(ta_name, LV_ALIGN_CENTER, 0, -40);
    lv_textarea_set_placeholder_text(ta_name, "bilndboxname");
    lv_textarea_set_max_length(ta_name, 63);

    // 确认回收按钮
    lv_obj_t *btn_ok = lv_btn_create(bilndboxrecycle_scr);
    lv_obj_align(btn_ok, LV_ALIGN_CENTER, 0, 20);
    lv_obj_t *label_ok = lv_label_create(btn_ok);
    lv_obj_add_style(label_ok, &style_chs, 0);
    lv_label_set_text(label_ok, "确认回收");
    lv_obj_center(label_ok);
    lv_obj_add_event_cb(btn_ok, recycle_confirm_cb, LV_EVENT_CLICKED, ta_name);

    // 返回首页按钮
    lv_obj_t *btn_back = lv_btn_create(bilndboxrecycle_scr);
    lv_obj_align(btn_back, LV_ALIGN_CENTER, 0, 80);
    lv_obj_t *label_back = lv_label_create(btn_back);
    lv_obj_add_style(label_back, &style_chs, 0);
    lv_label_set_text(label_back, "返回首页");
    lv_obj_center(label_back);
    lv_obj_add_event_cb(btn_back, ad_click_mainpage_cb, LV_EVENT_CLICKED, NULL);

    //键盘事件
    lv_obj_add_event_cb(ta_name, textarea_event_cb, LV_EVENT_ALL, NULL);
}

//预购盲盒界面
void preorderbox_page()
{
    //初始化界面
    lv_obj_t *browse_scr = lv_obj_create(NULL);
    lv_scr_load_anim(browse_scr, LV_SCR_LOAD_ANIM_MOVE_LEFT, 500, 0, false);
    lv_scr_load(browse_scr);
    //初始化字体库
    ensure_chs_style();

    //背景设置
    lv_obj_set_style_bg_color(browse_scr, lv_color_hex(0x000000), 0);      // 渐变起始色（顶部，黑色）
    lv_obj_set_style_bg_grad_color(browse_scr, lv_color_hex(0x333333), 0); // 渐变结束色（底部，深灰色）
    lv_obj_set_style_bg_grad_dir(browse_scr, LV_GRAD_DIR_VER, 0);          // 渐变方向：垂直

    //顶部居中位置设置欢迎文字
    lv_obj_t *label_title = lv_label_create(browse_scr);
    lv_obj_add_style(label_title, &style_chs, 0);
    lv_label_set_text(label_title, "预购盲盒预览");
    lv_obj_align(label_title, LV_ALIGN_TOP_MID, 0, 0);
    lv_obj_t *label2_title = lv_label_create(browse_scr);
    lv_obj_add_style(label2_title, &style_chs, 0);
    lv_label_set_text(label2_title, "点击商品了解价格等详情信息");
    lv_obj_align(label2_title, LV_ALIGN_TOP_MID, 0, 30);

    //右上角设置返回按钮
    lv_obj_t * backlabel;//返回
    lv_obj_t * btn_back = lv_btn_create(browse_scr);
    lv_obj_add_event_cb(btn_back, backlabel, LV_EVENT_ALL, NULL);
    lv_obj_align(btn_back, LV_ALIGN_TOP_RIGHT, 0, 0);
    lv_obj_remove_flag(btn_back, LV_OBJ_FLAG_PRESS_LOCK);
    
    backlabel = lv_label_create(btn_back);
    lv_obj_add_style(backlabel,&style_chs,0);
    lv_label_set_text(backlabel,"返回");
    lv_obj_center(backlabel);

    lv_obj_add_event_cb(btn_back, ad_click_mainpage_cb,LV_EVENT_CLICKED, NULL);

    //调用goods.c方法，直接加载后面的页面
    preorder_goods_display_all(browse_scr);
    printf("------------------------进入预购界面!-----------------------\n");
}

//购买对应的商品详情界面(继承浏览界面的内存)
void preorderpopmart_page(int idx)
{
    selected_quantity = 1; // 每次进入重置为 1
    //初始化界面
    lv_obj_t *buy_scr = lv_obj_create(NULL);
    lv_scr_load_anim(buy_scr, LV_SCR_LOAD_ANIM_MOVE_LEFT, 500, 0, false);
    lv_scr_load(buy_scr);
    ensure_chs_style();

    //背景设置
    lv_obj_set_style_bg_color(buy_scr, lv_color_hex(0x000000), 0);      // 渐变起始色（顶部，黑色）
    lv_obj_set_style_bg_grad_color(buy_scr, lv_color_hex(0x333333), 0); // 渐变结束色（底部，深灰色）
    lv_obj_set_style_bg_grad_dir(buy_scr, LV_GRAD_DIR_VER, 0);          // 渐变方向：垂直

    // 显示商品图片
    lv_obj_t *img = lv_img_create(buy_scr);
    lv_img_set_src(img, popmart_products_preorder[idx].img_src);
    lv_obj_align(img, LV_ALIGN_TOP_MID, -300, 50);

    // 商品名字
    lv_obj_t *name_label = lv_label_create(buy_scr);
    lv_obj_add_style(name_label, &style_chs, 0);
    lv_label_set_text_fmt(name_label, "盲盒名字:%s", popmart_products_preorder[idx].name);
    lv_obj_align(name_label, LV_ALIGN_TOP_MID, -300, 10);

    // 显示价格
    lv_obj_t *price_label = lv_label_create(buy_scr);
    lv_obj_add_style(price_label, &style_chs, 0);
    lv_label_set_text_fmt(price_label, "价格: %d 元", popmart_products_preorder[idx].price);
    lv_obj_align(price_label, LV_ALIGN_BOTTOM_MID, 0, -400);

    //显示积分
    lv_obj_t *points_label = lv_label_create(buy_scr);
    lv_obj_add_style(points_label, &style_chs, 0);
    lv_label_set_text_fmt(points_label, "兑换所需积分: %d", popmart_products_preorder[idx].points);
    lv_obj_align(points_label, LV_ALIGN_BOTTOM_MID, 0, -370);

    //取货日期
    lv_obj_t *pickup_label = lv_label_create(buy_scr);
    lv_obj_add_style(pickup_label, &style_chs, 0);
    lv_label_set_text(pickup_label, "取货日期：2025-08-13 后可领取");
    lv_obj_align(pickup_label, LV_ALIGN_BOTTOM_MID, 0, -340);

    //定义四个按钮(购买方式)
    lv_obj_t * wechatlabel;//微信支付
    lv_obj_t * btn_wechatpay = lv_btn_create(buy_scr);
    lv_obj_align(btn_wechatpay, LV_ALIGN_CENTER, -100, -50);
    lv_obj_remove_flag(btn_wechatpay, LV_OBJ_FLAG_PRESS_LOCK);
    wechatlabel = lv_label_create(btn_wechatpay);
    lv_obj_add_style(wechatlabel,&style_chs,0);
    lv_label_set_text(wechatlabel,"微信支付");
    lv_obj_center(wechatlabel);
    //点击事件
    lv_obj_add_event_cb(btn_wechatpay, btn_wechatpreorder_cb, LV_EVENT_CLICKED, (void*)(uintptr_t)idx);

    //设置支付宝支付按钮
    lv_obj_t * alipaylabel;//支付宝支付
    lv_obj_t * btn_alipay = lv_btn_create(buy_scr);
    lv_obj_add_event_cb(btn_alipay, alipaylabel, LV_EVENT_ALL, NULL);
    lv_obj_align(btn_alipay, LV_ALIGN_CENTER, 100, -50);
    lv_obj_remove_flag(btn_alipay, LV_OBJ_FLAG_PRESS_LOCK);
    
    alipaylabel = lv_label_create(btn_alipay);
    lv_obj_add_style(alipaylabel,&style_chs,0);
    lv_label_set_text(alipaylabel,"支付宝支付");
    lv_obj_center(alipaylabel);
    //点击事件
    lv_obj_add_event_cb(btn_alipay, btn_aliyunpreorder_cb, LV_EVENT_CLICKED, (void*)(uintptr_t)idx);

    //设置会员卡支付按钮
    lv_obj_t * membershippaylabel;//会员卡支付
    lv_obj_t * btn_membershippay = lv_btn_create(buy_scr);
    lv_obj_add_event_cb(btn_membershippay, membershippaylabel, LV_EVENT_ALL, NULL);
    lv_obj_align(btn_membershippay, LV_ALIGN_CENTER, -100, 50);
    lv_obj_remove_flag(btn_membershippay, LV_OBJ_FLAG_PRESS_LOCK);
    
    membershippaylabel = lv_label_create(btn_membershippay);
    lv_obj_add_style(membershippaylabel,&style_chs,0);
    lv_label_set_text(membershippaylabel,"会员卡支付");
    lv_obj_center(membershippaylabel);
    //点击事件
    lv_obj_add_event_cb(btn_membershippay, btn_membershippreorder_cb, LV_EVENT_CLICKED, (void*)(uintptr_t)idx);
    //btn_membershipbuy_cb
    //设置积分兑换商品
    lv_obj_t * pointsexchangelabel;//盲盒回收
    lv_obj_t * btn_pointexchange = lv_btn_create(buy_scr);
    lv_obj_add_event_cb(btn_pointexchange, pointsexchangelabel, LV_EVENT_ALL, NULL);
    lv_obj_align(btn_pointexchange, LV_ALIGN_CENTER, 100, 50);
    lv_obj_remove_flag(btn_pointexchange, LV_OBJ_FLAG_PRESS_LOCK);

    pointsexchangelabel = lv_label_create(btn_pointexchange);
    lv_obj_add_style(pointsexchangelabel,&style_chs,0);
    lv_label_set_text(pointsexchangelabel,"积分兑换");
    lv_obj_center(pointsexchangelabel);
    //点击事件
    lv_obj_add_event_cb(btn_pointexchange, btn_pointsexchangepreorder_cb, LV_EVENT_CLICKED, (void*)(uintptr_t)idx);

    //返回上一级页面
    lv_obj_t * backlabel;
    lv_obj_t * btn_back = lv_btn_create(buy_scr);
    lv_obj_add_event_cb(btn_back, backlabel, LV_EVENT_ALL, NULL);
    lv_obj_align(btn_back, LV_ALIGN_TOP_RIGHT, 0, 0);
    lv_obj_remove_flag(btn_back, LV_OBJ_FLAG_PRESS_LOCK);

    backlabel = lv_label_create(btn_back);
    lv_obj_add_style(backlabel,&style_chs,0);
    lv_label_set_text(backlabel,"返回");
    lv_obj_center(backlabel);
    //点击事件
    lv_obj_add_event_cb(btn_back, btn_buypopmart_cb, LV_EVENT_CLICKED, (void*)(uintptr_t)idx);
}