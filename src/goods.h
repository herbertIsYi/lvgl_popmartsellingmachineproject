#ifndef GOODS_H
#define GOODS_H
/*
商品
*/
// ======= 商品数据结构 =======
typedef struct {
    const void *img_src; // 图片资源指针
    const char *name;    // 商品名字
    int stock;           // 剩余库存
    int price;           // 商品价格
    int points;          // 获取商品需要的积分
} Product;
// 预购商品数据结构
typedef struct{
    const void *img_src; // 图片资源指针
    const char *name;    // 商品名字
    // int stock;           // 剩余库存
    int price;           // 商品价格
    int points;          // 获取商品需要的积分
    char pickup_date[20];// 取货日期 YYYY-MM-DD
    int is_picked;       // 0=未取货, 1=已取货
} Preorderproduct;

//记录被购买的盲盒
typedef struct {
    char name[64];   //盲盒名称
    int price;       // 盲盒价格
    int is_recycled; // 0=未回收, 1=已回收  盲盒状态
} PurchasedBox;

typedef struct {
    char name[64];       // 商品名称
    int price;           // 商品价格
    int points;          // 积分兑换所需积分
    char pickup_date[20];// 取货日期 YYYY-MM-DD
    int is_picked;       // 0=未取货, 1=已取货
} PreorderBox;

extern PurchasedBox purchased_list[100];
extern PreorderBox preorder_list[100];
extern int purchased_count;
extern int preorder_count;
extern Product popmart_products[12];

extern Preorderproduct popmart_products_preorder[12];

extern int temp_points;//临时积分

//商品位置数组
extern int buypopmart_pos[12][2];

extern int pre_orderpopmart_pos[12][2];

// 存库存标签的全局数组，方便后续更新
extern lv_obj_t *popmart_stock_labels[12];

void goods_display_all(lv_obj_t *parent);

void preorder_goods_display_all(lv_obj_t *parent);

void recycle_box(const char *box_name);

void record_purchase(int product_index);

void record_exchange(int product_index, int points_used);

void record_preorder(int product_index, const char *pickup_date);
#endif