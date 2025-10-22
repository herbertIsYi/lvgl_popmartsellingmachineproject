#ifndef UI_H
#define UI_H
/*
ui.h接口文件，用于调用ui.c文件中的各个方法
*/
// 引用图片
LV_IMG_DECLARE(popmartloading);
LV_IMG_DECLARE(popadsone);
LV_IMG_DECLARE(popadstwo);
LV_IMG_DECLARE(popadsthree);
LV_IMG_DECLARE(poppageone);
LV_IMG_DECLARE(poppagetwo);
LV_IMG_DECLARE(poppagethree);
LV_IMG_DECLARE(poppagefour);
LV_IMG_DECLARE(poppagefive);
LV_IMG_DECLARE(bilndboxone);
LV_IMG_DECLARE(bilndboxtwo);
LV_IMG_DECLARE(bilndboxthree);
LV_IMG_DECLARE(bilndboxfour);
LV_IMG_DECLARE(bilndboxfive);
LV_IMG_DECLARE(bilndboxsix);
LV_IMG_DECLARE(bilndboxseven);
LV_IMG_DECLARE(bilndboxeight);
LV_IMG_DECLARE(bilndboxnine);
LV_IMG_DECLARE(bilndboxten);
LV_IMG_DECLARE(bilndboxeleven);
LV_IMG_DECLARE(bilndboxtwelve);
LV_IMG_DECLARE(pre_oderbilndboxone);
LV_IMG_DECLARE(pre_oderbilndboxtwo);
LV_IMG_DECLARE(pre_oderbilndboxthree);
LV_IMG_DECLARE(pre_oderbilndboxfour);
LV_IMG_DECLARE(pre_oderbilndboxfive);
LV_IMG_DECLARE(pre_oderbilndboxsix);
LV_IMG_DECLARE(pre_oderbilndboxseven);
LV_IMG_DECLARE(pre_oderbilndboxeight);
LV_IMG_DECLARE(pre_oderbilndboxnine);
LV_IMG_DECLARE(pre_oderbilndboxten);
LV_IMG_DECLARE(pre_oderbilndboxeleven);
LV_IMG_DECLARE(pre_oderbilndboxtwelve);


//字体全局变量以及样式全局变量设置
extern lv_style_t style_chs;
extern int style_chs_inited;
extern lv_style_t style_bg; //背景图片定义
extern lv_style_t style_indic;

//轮播图片全局变量设置
extern int current_ad_index;
extern lv_obj_t *ad_img_obj; // 当前显示的图片对象
extern const char *ad_images[];

//字体库
void ensure_chs_style();
void ensure_chs_style_msg();//弹窗字体

//弹窗全局变量
extern lv_style_t style_chs_msg;
extern int style_chs_inited_msg;

// 定义购买界面的数量变量
extern int selected_quantity;

// 数量标签对象（方便回调更新）
extern lv_obj_t *quantity_label;

//弹窗事件
void show_popup(const char *msg_text, lv_event_cb_t ok_cb);
void apply_chinese_style_to_all_labels(lv_obj_t *root, lv_style_t *style); //弹窗字体

//页面加载事件
static void go_to_adsplaying_screen(lv_event_t *e);

//定义一个定时器
extern lv_timer_t *ad_timer;

//键盘事件
extern lv_obj_t *kb; // 全局键盘对象

//点击事件声明
void ad_click_mainpage_cb(lv_event_t *e);
static void ad_switch_timer_cb(lv_timer_t *time);
static void btn_buypopmart_cb(lv_event_t *e);
void event_popmartbuy_select(lv_event_t *e);
void event_popmartpreorder_select(lv_event_t *e);
static void btn_sendcode_cb(lv_event_t *e);
static void btn_register_cb(lv_event_t *e);
static void recharge_confirm_cb(lv_event_t *e);//充值点击事件
void btn_hold_page(lv_event_t *e);
void btn_go_to_main_page(lv_event_t *e);
void btn_go_to_topup_page(lv_event_t *e);

//购买增加功能
static void btn_increase_cb(lv_event_t *e);
//购买减少功能
static void btn_decrease_cb(lv_event_t *e);

void loadingscreen();//开机加载界面
void ads_playing(lv_obj_t *parent);//广告轮播界面
void main_page(); //主页界面
void browsepopmart_page(); //购买界面
void buypopmart_page(int idx);//购买详情界面
void membershipchoice_page();//选择界面
void membershiplog_page();//会员登录界面
void membershipreg_page();//会员注册界面
void member_topup(lv_obj_t *parent);//会员充值界面
void bilndboxrecycle_page();//盲盒回收界面
void preorderbox_page();//预购盲盒界面
void preorderpopmart_page(int idx); //预购盲盒具体界面


#endif