#ifndef PLAYER_H
#define PLAYER_H
/*
支付方法
*/

extern int selected_product_index; // 记录当前购买商品索引

//引用支付图片
LV_IMG_DECLARE(wechatpaypic);
LV_IMG_DECLARE(alipaypic);

//键盘事件
static void textarea_event_cb(lv_event_t *e);

//返回首页事件
static void popup_paysuccess_adsscreen(lv_event_t *e);
static void popup_payfail_adsscreen(lv_event_t *e);
static void btn_confirm_wechatpay_cb(lv_event_t *e);
static void btn_confirm_aliyunpay_cb(lv_event_t *e);
static void btn_confirm_wechatpreorder_cb(lv_event_t *e);

//微信支付
void wechatpay(int idx);
void aliyunpay(int idx);
void membershippay(int product_index);
void pointspay(int points_idx);
void wechatpreorder(int idx);
void aliyunpreorder(int idx);
void membershippreorder(int product_index);
void pointspreorder(int points_idx);

#endif