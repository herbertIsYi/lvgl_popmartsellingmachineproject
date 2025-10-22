# LVGL on top of Linux graphics stack

Example project to use LVGL on top of Linux graphics stack.
Currently supported backends are either legacy framebuffer
(fbdev), modern DRM/KMS, or SDL2.

By default, legacy framebuffer backend uses `/dev/fb0` device node,
DRM/KMS backend uses '/dev/dri/card0' card node, SDL2 uses window
resolution of 800x480.

Check out this blog post for a step by step tutorial:
https://blog.lvgl.io/2018-01-03/linux_fb

## Clone the project

Clone the LVGL Framebuffer Demo project and its related sub modules.

```
git clone https://github.com/lvgl/lv_port_linux.git
cd lv_port_linux/
git submodule update --init --recursive
```

## Select graphics backend (optional)

To use legacy framebuffer (fbdev) support, adjust `lv_conf.h` as follows:
```
#define LV_USE_LINUX_FBDEV	1
#define LV_USE_LINUX_DRM	0
#define LV_USE_SDL		0
```

To use modern DRM/KMS support, adjust `lv_conf.h` as follows:
```
#define LV_USE_LINUX_FBDEV	0
#define LV_USE_LINUX_DRM	1
#define LV_USE_SDL		0
```

To use SDL2 support, adjust `lv_conf.h` as follows:
```
#define LV_USE_LINUX_FBDEV	0
#define LV_USE_LINUX_DRM	0
#define LV_USE_SDL		1
```

## Build the project (cmake or Makefile)

### cmake

```
mkdir build
cd build 
cmake ..
make -j
```

### Makefile

```
make -j
```

## Environment variables

Environment variables can be set to modify behavior of the demo.
The following variables are supported.

### Legacy framebuffer (fbdev)

- `LV_LINUX_FBDEV_DEVICE` - override default (`/dev/fb0`) framebuffer device node.

### DRM/KMS

- `LV_LINUX_DRM_CARD` - override default (`/dev/dri/card0`) card.

### SDL2

- `LV_SDL_VIDEO_WIDTH` - width of SDL2 surface (default `800`).
- `LV_SDL_VIDEO_HEIGHT` - height of SDL2 surface (default `480`).

## Run the demo application

### As root

Normal users don't have access to `/dev/fb0` so use `sudo` (or see below) : 

cmake:
```
cd ../bin
sudo main
```

Makefile:
```
cd build/bin/
sudo main
```

### Userland

You can give a normal user access to the framebuffer by adding them to the `video` group : 


cmake:
```
sudo adduser $USER video
newgrp video
cd ../bin
./main
```

Makefile:
```
sudo adduser $USER video
newgrp video
cd build/bin/
./main
```
项目软件环境：
C语言 LVGL V9.2版本 MQTT
项目硬件环境：
蜂鸣器
GEC6818 开发平台采用的是三星 64 位八核 Cortex-A53 架构的 S5P6818 芯片，下面是芯片主要参数：
型号	S5P6818
上市时间	2014 年
工艺制程	28nm
CPU 主频	1.4G+
封装尺寸	0.65mm 引脚间距，17*17mm^2^
513-FCBGA 封装
CPU 架构	Cortex-A53 八核
缓存容量	32KB*4 I/D 缓存
1MB 二级缓存
DDR3 接口	单通道 32 位数据总线
高达800MHz 工作频率
多媒体解码	H.263，H.264，MPEG1，MPEG2
MEG4，VC1，VP8，Theora，AVS
RV8/9/10，MJPEG(几乎全格式)
多媒体编码	H.263，H.264
MPEG4，MJPEG
显示接口	RGB，MIPI，LVDS
最大显示分辨率	2048*1280
以太网接口	集成千兆以太网控制器
GPIO 电平	3.3V
ADC	8 路 12 bit 0~1.8V
USB 接口	1 路 HOST
1 路 HSIC
1 路 OTG
芯片 ID	支持 128BIT 唯一 ID 号
编译思路：
必须要分成多文件编译
项目总体思路：
1.必须要有开机动画，动画内容符合泡泡玛特盲盒售卖机的主题，全页面具有广告播放功能，体现产品的智能化特点。
2.产品启动并显示完开机动画之后可以显示主界面，要求产品的GUI设计采用LVGL图形库实现，
3.用户可以通过触摸屏选择盲盒系列，并查看每个系列的盲盒介绍和价格。支付方式支持微信支付、支付宝支付和会员卡支付。支付成功后，售卖机将自动出货。
4.要求产品具有广告播放功能，为影院提供广告发布功能，用于发布宣传视频、活动信息、紧急通告等。要求可以循环播放指定路径下的广告图片(BMP、JPG、PNG)。
5.会员充值功能，和之前的影院自助取票机逻辑相同。但是需要进行注册会员，必须要连接云服务器并且根据手机号发送验证码。
6.实时显示库存状态，用户端可以通过操作查看各个泡泡马特的存货状况，当某一泡泡马特存货不足时，会提醒管理员进行补货
7.泡泡马特要有价格标签，可以新出一个折扣功能。
8.系统支持盲盒预售功能。预售和普通购买逻辑相同，但是用户进行了预购买操作以后，会出现“您将在某年某月某日前来领取盲盒”。
9.支持盲盒回收功能。用户能将不喜欢的盲盒放入回收箱（因为这里是模拟，所以需要在终端输入盲盒的相关信息）
10.要设计产品的logo,而且项目能满足用户的实际需求。要编写测试文档。
 
思路点：
1.开机动画后，先进入广告播放界面。当用户点击进入浏览界面时，界面直接展示泡泡玛特盲盒商品以及某些泡泡玛特盲盒的价格折扣。
2.当确定购买泡泡玛特后，才能选择会员卡号支付。
3.广告要一直流动式播放，用户点一下才会展示商品界面。
4.商品展示界面最下方要设置一个返回键。
5.会员注册是用手机进行注册，验证码符合要求才能正常注册。手机号就是会员卡号。
6.会员登录界面，输入会员卡后要判断该会员是否已经处于登录状态。
7.支付成功后，对应的盲盒库存会减少，如果盲盒数量小于5个，当用户购买该盲盒时，终端会向服务器发送警告：缺少库存。
8.广告必须要持续播放/流动播放。
9.11张全屏大图
 
盲盒需求(结构体)：
1.普通的盲盒要有价格 库存数量。
2.盲盒的价格要有一定的折扣。
3.拥有积分系统，积分高到一定程度可以兑换盲盒。
4.系统中的所有盲盒要有积分兑换功能。
 
会员需求(结构体)：
1.会员要用电话号码(国内)进行注册，电话号码就是会员卡号。
2.必须要有验证码发送功能(发送验证码后120s内必须操作)。
3.验证码必须要符合服务器发送的验证码，如果不符合，则直接
 
预购盲盒需求(结构体):
1.必须要有价格 库存 以及预售时间。
2.用户预购盲盒后，必须要显示在多少天后前来售货点领取盲盒。
 
积分兑换系统(结构体)：
1.可以用积分兑换所有盲盒，正常盲盒和预售盲盒都可以。
2.积分系统要有上限，用宏定义限制。
 
盲盒图片分辨率：
1.160x220px 32bit
 
验证码注册思路(不使用真实的手机号)：
1.本机终端需要创建一个方法/程序对云服务器发送请求(请求发送验证码)
2.云服务器端需要创建一个程序/API专门接受本机终端的发送验证码的请求
3.云服务器在接收了本机终端的请求之后，发送验证码到手机/终端中
4.终端输入验证码，输入完成之后点击确定按钮
PS:验证码可以用字符串或者结构体进行全局变量的储存。不使用真实的手机号，只要云服务器能响应用户的验证码发送请求即可。
 
蜂鸣器运用：
1.将蜂鸣器的接口以及程序与自己开发的程序相连接
2.如果用户购买成功/支付成功/预购成功/注册成功/登录成功/回收成功，蜂鸣器响1s

