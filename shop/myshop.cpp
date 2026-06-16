/**
 * myshop.cpp - 模拟京东电商平台 (C风格实现)
 * ============================================
 * 架构：交互层(菜单) → 功能层(业务逻辑) → 数据层(内存容器+文件持久化)
 * 约束：不使用OOP, 尽量少用struct/enum, 不使用STL
 *
 * 模块划分：
 *   1. 注册登录模块 (auth)
 *   2. 买家功能模块 (buyer)
 *   3. 卖家功能模块 (seller)
 *   4. 评价模块 (review)
 *   5. 积分模块 (points)
 *   6. 等级模块 (level)
 *   7. 数据持久化模块 (data_io)
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

/* ==============================
 * 常量定义
 * ============================== */
#define MAX_PRODUCTS        1000    /* 最大商品数 */
#define MAX_USERS           100     /* 最大用户数 */
#define MAX_ORDERS          5000    /* 最大订单数 */
#define MAX_REVIEWS         10000   /* 最大评价数 */
#define MAX_CART_ITEMS      100     /* 每用户购物车最大项数 */
#define MAX_ORDER_ITEMS     100     /* 每订单最大商品项数 */
#define MAX_STR_LEN         512     /* 通用字符串长度 */
#define MAX_NAME_LEN        64      /* 用户名/商品名长度 */
#define MAX_PWD_LEN         32      /* 密码最大长度 */
#define MAX_CATEGORY_LEN    32      /* 分类名最大长度 */
#define MAX_DESC_LEN        512     /* 描述最大长度 */
#define MAX_ADDR_LEN        256     /* 地址最大长度 */
#define MAX_REPLY_LEN       512     /* 回复最大长度 */
#define MAX_TIME_LEN        32      /* 时间字符串长度 */
#define MAX_LINE_LEN        2048    /* 文件单行最大长度 */

/* 订单状态 */
#define ORDER_STATUS_PENDING    0   /* 待发货 */
#define ORDER_STATUS_SHIPPED    1   /* 已发货 */
#define ORDER_STATUS_RECEIVED   2   /* 已收货（买家确认） */
#define ORDER_STATUS_COMPLETED  3   /* 已完成（卖家确认） */
#define ORDER_STATUS_CANCELLED  4   /* 已取消 */

/* 角色 */
#define ROLE_BUYER  0   /* 买家 */
#define ROLE_SELLER 1   /* 卖家 */

/* 预定义商品分类 */
#define CATEGORY_COUNT 8
static const char* g_categories[CATEGORY_COUNT] = {
    "food",
    "digital products",
    "dress",
    "electrical appliance",
    "toy",
    "care products",
    "stationery & office supplies",
    "accessories"
};

/* 等级阈值 */
#define LEVEL_1_EXP  0
#define LEVEL_2_EXP  100
#define LEVEL_3_EXP  300
#define LEVEL_4_EXP  600
#define LEVEL_5_EXP  1000

/* ==============================
 * 数据结构定义
 * ============================== */

/* 购物车项 */
typedef struct {
    int product_id;    /* 商品ID */
    int quantity;      /* 数量 */
} CartItem;

/* 订单商品明细项 */
typedef struct {
    int product_id;              /* 商品ID */
    char product_name[MAX_NAME_LEN]; /* 商品名称(快照) */
    float price;                 /* 单价(快照) */
    int quantity;                /* 数量 */
    int reviewed;                /* 0=未评价, 1=已评价 */
} OrderItem;

/* 订单 */
typedef struct {
    int order_id;                /* 订单ID(自增) */
    char username[MAX_NAME_LEN]; /* 下单用户名 */
    OrderItem items[MAX_ORDER_ITEMS]; /* 商品明细 */
    int item_count;              /* 商品项数 */
    float total;                 /* 订单总额（实付金额） */
    float raw_total;             /* 原始商品总额（折扣前） */
    int points_used;             /* 使用的积分 */
    int points_earned;           /* 获得的积分 */
    int exp_earned;              /* 获得的经验 */
    int status;                  /* 订单状态 0/1/2/3 */
    char timestamp[MAX_TIME_LEN]; /* 下单时间 */
} Order;

/* 商品 */
typedef struct {
    int id;                     /* 8位唯一商品ID */
    char name[MAX_NAME_LEN];    /* 商品名称 */
    char category[MAX_CATEGORY_LEN]; /* 分类 */
    float price;                /* 单价 */
    int stock;                  /* 库存 */
    char description[MAX_DESC_LEN]; /* 描述 */
    int sales;                  /* 累计销量 */
    int is_active;              /* 1=在售, 0=已下架 */
    char seller[MAX_NAME_LEN];  /* 所属卖家用户名 */
} Product;

/* 用户 */
typedef struct {
    char username[MAX_NAME_LEN]; /* 用户名(唯一) */
    char password[MAX_PWD_LEN];  /* 密码 */
    float balance;              /* 账户余额 */
    int role;                   /* 0=买家, 1=卖家 */
    char address[MAX_ADDR_LEN]; /* 收货地址 */
    CartItem cart[MAX_CART_ITEMS]; /* 购物车 */
    int cart_count;             /* 购物车项数 */
    int points;                 /* 积分 */
    int level;                  /* 等级 (1~5) */
    int exp;                    /* 经验值 */
} User;

/* 评价 */
typedef struct {
    int product_id;             /* 关联商品ID */
    int order_id;               /* 关联订单ID */
    char reviewer[MAX_NAME_LEN]; /* 评价者用户名 */
    int rating;                 /* 评分 1~5 */
    char content[MAX_DESC_LEN]; /* 评价内容 */
    char reply[MAX_REPLY_LEN];  /* 卖家回复 */
    int has_reply;              /* 0=未回复, 1=已回复 */
} Review;

/* ==============================
 * 全局数据容器
 * ============================== */
static Product g_products[MAX_PRODUCTS];   /* 商品表 */
static int     g_product_count = 0;        /* 当前商品数 */

static User    g_users[MAX_USERS];         /* 用户表 */
static int     g_user_count = 0;           /* 当前用户数 */

static Order   g_orders[MAX_ORDERS];       /* 订单表 */
static int     g_order_count = 0;          /* 当前订单数 */
static int     g_next_order_id = 1001;     /* 下一个订单ID */

static Review  g_reviews[MAX_REVIEWS];     /* 评价表 */
static int     g_review_count = 0;         /* 当前评价数 */

static int     g_current_user_index = -1;  /* 当前登录用户索引(-1=未登录) */

/* ==============================
 * 全部函数声明
 * ============================== */

/* --- 工具函数 --- */
void clear_screen(void);
void clear_input_buffer(void);
int  get_int_input(const char* prompt);
float get_float_input(const char* prompt);
void get_string_input(const char* prompt, char* buffer, int max_len);
void get_current_time_str(char* buffer, int max_len);
int  generate_random_id(void);
int  is_product_id_unique(int id);
int  is_username_unique(const char* username);
int  find_user_by_name(const char* username);
int  find_product_by_id(int product_id);
int  find_order_by_id(int order_id);
void press_enter_to_continue(void);

/* --- 数据持久化模块 (data_io) --- */
int  load_users(void);
int  save_users(void);
int  load_products(void);
int  save_products(void);
int  load_orders(void);
int  save_orders(void);
int  load_reviews(void);
int  save_reviews(void);
int  load_carts(void);
int  save_carts(void);
int  load_all_data(void);
int  save_all_data(void);

/* --- 注册登录模块 (auth) --- */
void menu_register(void);
void menu_login(void);
void menu_logout(void);

/* --- 买家功能模块 (buyer) --- */
void buyer_menu(void);
void buyer_view_personal_info(void);
void buyer_recharge(void);
void buyer_change_address(void);
void buyer_browse_products(void);
void buyer_view_cart(void);
void buyer_purchase_from_cart(void);
void buyer_order_management(void);
void buyer_view_orders(void);
void buyer_cancel_order(void);
void buyer_confirm_receipt(void);

/* --- 卖家功能模块 (seller) --- */
void seller_menu(void);
void seller_publish_product(void);
void seller_manage_products(void);
void seller_edit_product(void);
void seller_delist_product(void);
void seller_view_orders(void);
void seller_update_order_status(void);

/* --- 评价模块 (review) --- */
void buyer_review_menu(void);
void buyer_post_review(void);
void buyer_view_product_reviews(void);
void buyer_delete_review(void);
void seller_reply_review(void);
float get_product_avg_rating(int product_id);
void  display_reviews_for_product(int product_id);

/* --- 积分模块 (points) --- */
int  calc_earned_points(float amount);
int  calc_points_deduction(int points, float order_total);
void buyer_view_points_and_level(void);

/* --- 等级模块 (level) --- */
int  calc_earned_exp(float amount);
void update_user_level(User* user);
float get_level_discount(int level);

/* --- 主菜单 --- */
void main_menu(void);

/* ==============================
 * 工具函数实现
 * ============================== */

/**
 * 清屏（跨平台）
 */
void clear_screen(void) {
#ifdef _WIN32
    system("cls");
#else
    system("clear");
#endif
}

/**
 * 清除输入缓冲区
 */
void clear_input_buffer(void) {
    int c;
    while ((c = getchar()) != '\n' && c != EOF) {}
}

/**
 * 获取整数输入，带提示
 */
int get_int_input(const char* prompt) {
    int value;
    printf("%s", prompt);
    while (scanf("%d", &value) != 1) {
        clear_input_buffer();
        printf("输入无效，请重新输入: ");
    }
    clear_input_buffer();
    return value;
}

/**
 * 获取浮点数输入，带提示
 */
float get_float_input(const char* prompt) {
    float value;
    printf("%s", prompt);
    while (scanf("%f", &value) != 1) {
        clear_input_buffer();
        printf("输入无效，请重新输入: ");
    }
    clear_input_buffer();
    return value;
}

/**
 * 获取字符串输入（可含空格），带提示
 */
void get_string_input(const char* prompt, char* buffer, int max_len) {
    printf("%s", prompt);
    if (fgets(buffer, max_len, stdin) == NULL) {
        buffer[0] = '\0';
        return;
    }
    /* 去除末尾换行符 */
    int len = (int)strlen(buffer);
    if (len > 0 && buffer[len - 1] == '\n') {
        buffer[len - 1] = '\0';
    } else if (len == max_len - 1) {
        clear_input_buffer();
    }
}

/**
 * 获取当前时间字符串 YYYY-MM-DD HH:MM:SS
 */
void get_current_time_str(char* buffer, int max_len) {
    time_t now = time(NULL);
    struct tm t;
#ifdef _WIN32
    localtime_s(&t, &now);
#else
    t = *localtime(&now);
#endif
    snprintf(buffer, max_len, "%04d-%02d-%02d %02d:%02d:%02d",
             t.tm_year + 1900, t.tm_mon + 1, t.tm_mday,
             t.tm_hour, t.tm_min, t.tm_sec);
}

/**
 * 生成8位随机不重复商品ID
 */
int generate_random_id(void) {
    int id;
    /* 首次调用时设置随机种子 */
    static int seeded = 0;
    if (!seeded) {
        srand((unsigned int)time(NULL));
        seeded = 1;
    }
    do {
        id = 10000000 + rand() % 90000000; /* 10000000 ~ 99999999 */
    } while (!is_product_id_unique(id));
    return id;
}

/**
 * 检查商品ID是否唯一
 */
int is_product_id_unique(int id) {
    int i;
    for (i = 0; i < g_product_count; i++) {
        if (g_products[i].id == id) {
            return 0;
        }
    }
    return 1;
}

/**
 * 检查用户名是否唯一
 */
int is_username_unique(const char* username) {
    int i;
    for (i = 0; i < g_user_count; i++) {
        if (strcmp(g_users[i].username, username) == 0) {
            return 0;
        }
    }
    return 1;
}

/**
 * 根据用户名查找用户索引，未找到返回-1
 */
int find_user_by_name(const char* username) {
    int i;
    for (i = 0; i < g_user_count; i++) {
        if (strcmp(g_users[i].username, username) == 0) {
            return i;
        }
    }
    return -1;
}

/**
 * 根据商品ID查找商品索引，未找到返回-1
 */
int find_product_by_id(int product_id) {
    int i;
    for (i = 0; i < g_product_count; i++) {
        if (g_products[i].id == product_id) {
            return i;
        }
    }
    return -1;
}

/**
 * 根据订单ID查找订单索引，未找到返回-1
 */
int find_order_by_id(int order_id) {
    int i;
    for (i = 0; i < g_order_count; i++) {
        if (g_orders[i].order_id == order_id) {
            return i;
        }
    }
    return -1;
}

/**
 * 按回车继续
 */
void press_enter_to_continue(void) {
    printf("\n按回车键继续...");
    clear_input_buffer();
}

/* ==============================
 * 数据持久化模块实现 (data_io)
 * ============================== */

/**
 * 加载用户数据 users.txt
 * 格式: 用户名|密码|余额|角色|地址|积分|等级|经验
 */
int load_users(void) {
    FILE* fp = fopen("users.txt", "r");
    if (fp == NULL) {
        printf("[提示] 未找到 users.txt，首次运行将创建新文件。\n");
        return 0; /* 文件不存在不是错误 */
    }

    g_user_count = 0;
    char line[MAX_LINE_LEN];

    while (fgets(line, sizeof(line), fp) != NULL && g_user_count < MAX_USERS) {
        /* 去除末尾换行 */
        int len = (int)strlen(line);
        if (len > 0 && line[len - 1] == '\n') line[len - 1] = '\0';

        User* u = &g_users[g_user_count];
        memset(u, 0, sizeof(User)); /* 清零初始化 */

        char* token = strtok(line, "|");
        if (token == NULL) continue;
        strncpy(u->username, token, MAX_NAME_LEN - 1);

        token = strtok(NULL, "|");
        if (token == NULL) continue;
        strncpy(u->password, token, MAX_PWD_LEN - 1);

        token = strtok(NULL, "|");
        if (token == NULL) continue;
        u->balance = (float)atof(token);

        token = strtok(NULL, "|");
        if (token == NULL) continue;
        u->role = atoi(token);

        token = strtok(NULL, "|");
        if (token != NULL) {
            strncpy(u->address, token, MAX_ADDR_LEN - 1);
        } else {
            strcpy(u->address, "未设置");
        }

        token = strtok(NULL, "|");
        if (token != NULL) {
            u->points = atoi(token);
        } else {
            u->points = 0;
        }

        token = strtok(NULL, "|");
        if (token != NULL) {
            u->level = atoi(token);
        } else {
            u->level = 1;
        }

        token = strtok(NULL, "|");
        if (token != NULL) {
            u->exp = atoi(token);
        } else {
            u->exp = 0;
        }

        u->cart_count = 0;
        g_user_count++;
    }

    fclose(fp);
    printf("[加载] 用户数据加载完成，共 %d 条记录。\n", g_user_count);
    return 1;
}

/**
 * 保存用户数据 users.txt
 * 格式: 用户名|密码|余额|角色|地址|积分|等级|经验
 */
int save_users(void) {
    FILE* fp = fopen("users.txt", "w");
    if (fp == NULL) {
        printf("[错误] 无法写入 users.txt！\n");
        return 0;
    }

    int i;
    for (i = 0; i < g_user_count; i++) {
        User* u = &g_users[i];
        fprintf(fp, "%s|%s|%.2f|%d|%s|%d|%d|%d\n",
                u->username, u->password, u->balance, u->role,
                u->address, u->points, u->level, u->exp);
    }

    fclose(fp);
    return 1;
}

/**
 * 加载商品数据 products.txt
 * 格式: 商品ID|名称|分类|价格|库存|描述|销量|状态|卖家
 */
int load_products(void) {
    FILE* fp = fopen("products.txt", "r");
    if (fp == NULL) {
        printf("[提示] 未找到 products.txt，首次运行将创建新文件。\n");
        return 0;
    }

    g_product_count = 0;
    char line[MAX_LINE_LEN];

    while (fgets(line, sizeof(line), fp) != NULL && g_product_count < MAX_PRODUCTS) {
        int len = (int)strlen(line);
        if (len > 0 && line[len - 1] == '\n') line[len - 1] = '\0';

        Product* p = &g_products[g_product_count];
        memset(p, 0, sizeof(Product));

        char* token = strtok(line, "|");
        if (token == NULL) continue;
        p->id = atoi(token);

        token = strtok(NULL, "|");
        if (token == NULL) continue;
        strncpy(p->name, token, MAX_NAME_LEN - 1);

        token = strtok(NULL, "|");
        if (token == NULL) continue;
        strncpy(p->category, token, MAX_CATEGORY_LEN - 1);

        token = strtok(NULL, "|");
        if (token == NULL) continue;
        p->price = (float)atof(token);

        token = strtok(NULL, "|");
        if (token == NULL) continue;
        p->stock = atoi(token);

        token = strtok(NULL, "|");
        if (token != NULL) {
            strncpy(p->description, token, MAX_DESC_LEN - 1);
        }

        token = strtok(NULL, "|");
        if (token != NULL) {
            p->sales = atoi(token);
        }

        token = strtok(NULL, "|");
        if (token != NULL) {
            p->is_active = atoi(token);
        } else {
            p->is_active = 1;
        }

        token = strtok(NULL, "|");
        if (token != NULL) {
            strncpy(p->seller, token, MAX_NAME_LEN - 1);
        }

        g_product_count++;
    }

    fclose(fp);
    printf("[加载] 商品数据加载完成，共 %d 条记录。\n", g_product_count);
    return 1;
}

/**
 * 保存商品数据 products.txt
 * 格式: 商品ID|名称|分类|价格|库存|描述|销量|状态|卖家
 */
int save_products(void) {
    FILE* fp = fopen("products.txt", "w");
    if (fp == NULL) {
        printf("[错误] 无法写入 products.txt！\n");
        return 0;
    }

    int i;
    for (i = 0; i < g_product_count; i++) {
        Product* p = &g_products[i];
        fprintf(fp, "%d|%s|%s|%.2f|%d|%s|%d|%d|%s\n",
                p->id, p->name, p->category, p->price, p->stock,
                p->description, p->sales, p->is_active, p->seller);
    }

    fclose(fp);
    return 1;
}

/**
 * 加载订单数据 orders.txt
 * 格式:
 *   第1行: 订单ID|用户名|状态|实付总额|原始总额|使用积分|获得积分|获得经验|下单时间
 *   第2行: 明细数量 商品ID,商品名,单价,数量,已评价 ...
 */
int load_orders(void) {
    FILE* fp = fopen("orders.txt", "r");
    if (fp == NULL) {
        printf("[提示] 未找到 orders.txt，首次运行将创建新文件。\n");
        return 0;
    }

    g_order_count = 0;
    g_next_order_id = 1001;
    char line[MAX_LINE_LEN];

    while (fgets(line, sizeof(line), fp) != NULL && g_order_count < MAX_ORDERS) {
        int len = (int)strlen(line);
        if (len > 0 && line[len - 1] == '\n') line[len - 1] = '\0';

        Order* o = &g_orders[g_order_count];
        memset(o, 0, sizeof(Order));

        /* 解析概要行: 统计字段数以兼容新旧格式 */
        /* 新格式(9字段): ID|用户名|状态|实付总额|原始总额|使用积分|获得积分|获得经验|下单时间 */
        /* 旧格式(5字段): ID|用户名|状态|总额|下单时间 */
        char line_copy[MAX_LINE_LEN];
        strncpy(line_copy, line, MAX_LINE_LEN - 1);
        int field_count = 0;
        char* p = line_copy;
        while (*p) { if (*p == '|') field_count++; p++; }
        field_count++; /* 字段数 = |数 + 1 */

        char* token = strtok(line, "|");
        if (token == NULL) continue;
        o->order_id = atoi(token);

        token = strtok(NULL, "|");
        if (token == NULL) continue;
        strncpy(o->username, token, MAX_NAME_LEN - 1);

        token = strtok(NULL, "|");
        if (token == NULL) continue;
        o->status = atoi(token);

        token = strtok(NULL, "|");
        if (token == NULL) continue;
        o->total = (float)atof(token);

        if (field_count >= 8) {
            /* 新格式：有 raw_total, points_used, points_earned, exp_earned */
            token = strtok(NULL, "|");
            o->raw_total = (token != NULL) ? (float)atof(token) : o->total;

            token = strtok(NULL, "|");
            o->points_used = (token != NULL) ? atoi(token) : 0;

            token = strtok(NULL, "|");
            o->points_earned = (token != NULL) ? atoi(token) : 0;

            token = strtok(NULL, "|");
            o->exp_earned = (token != NULL) ? atoi(token) : 0;
        } else {
            /* 旧格式：剩余字段为下单时间 */
            o->raw_total = o->total;
            o->points_used = 0;
            o->points_earned = 0;
            o->exp_earned = 0;
        }

        token = strtok(NULL, "|");
        if (token != NULL) {
            strncpy(o->timestamp, token, MAX_TIME_LEN - 1);
        }

        /* 解析明细行: 明细数量 商品ID,商品名,单价,数量,已评价 ... */
        if (fgets(line, sizeof(line), fp) == NULL) break;
        len = (int)strlen(line);
        if (len > 0 && line[len - 1] == '\n') line[len - 1] = '\0';

        char* detail = line;
        /* 先读取明细数量 */
        char* space = strchr(detail, ' ');
        if (space != NULL) {
            *space = '\0';
            o->item_count = atoi(detail);
            detail = space + 1;
        }

        int j;
        for (j = 0; j < o->item_count && j < MAX_ORDER_ITEMS; j++) {
            /* 跳过前导空格 */
            while (*detail == ' ') detail++;

            /* 找下一个空格或结尾 */
            char* next = strchr(detail, ' ');
            if (next != NULL) *next = '\0';

            /* 解析: 商品ID,商品名,单价,数量,已评价 */
            char* sub = strtok(detail, ",");
            if (sub == NULL) break;
            o->items[j].product_id = atoi(sub);

            sub = strtok(NULL, ",");
            if (sub == NULL) break;
            strncpy(o->items[j].product_name, sub, MAX_NAME_LEN - 1);

            sub = strtok(NULL, ",");
            if (sub == NULL) break;
            o->items[j].price = (float)atof(sub);

            sub = strtok(NULL, ",");
            if (sub == NULL) break;
            o->items[j].quantity = atoi(sub);

            sub = strtok(NULL, ",");
            if (sub != NULL) {
                o->items[j].reviewed = atoi(sub);
            } else {
                o->items[j].reviewed = 0;
            }

            if (next != NULL) detail = next + 1;
            else break;
        }

        /* 更新下一个订单ID */
        if (o->order_id >= g_next_order_id) {
            g_next_order_id = o->order_id + 1;
        }

        g_order_count++;
    }

    fclose(fp);
    printf("[加载] 订单数据加载完成，共 %d 条记录。\n", g_order_count);
    return 1;
}

/**
 * 保存订单数据 orders.txt
 * 格式:
 *   第1行: 订单ID|用户名|状态|实付总额|原始总额|使用积分|获得积分|获得经验|下单时间
 *   第2行: 明细数量 商品ID,商品名,单价,数量,已评价 ...
 */
int save_orders(void) {
    FILE* fp = fopen("orders.txt", "w");
    if (fp == NULL) {
        printf("[错误] 无法写入 orders.txt！\n");
        return 0;
    }

    int i;
    for (i = 0; i < g_order_count; i++) {
        Order* o = &g_orders[i];
        fprintf(fp, "%d|%s|%d|%.2f|%.2f|%d|%d|%d|%s\n",
                o->order_id, o->username, o->status, o->total, o->raw_total,
                o->points_used, o->points_earned, o->exp_earned, o->timestamp);

        /* 明细行 */
        fprintf(fp, "%d", o->item_count);
        int j;
        for (j = 0; j < o->item_count; j++) {
            fprintf(fp, " %d,%s,%.2f,%d,%d",
                    o->items[j].product_id,
                    o->items[j].product_name,
                    o->items[j].price,
                    o->items[j].quantity,
                    o->items[j].reviewed);
        }
        fprintf(fp, "\n");
    }

    fclose(fp);
    return 1;
}

/**
 * 加载评价数据 reviews.txt
 * 格式: 商品ID|订单ID|评价者|评分|内容|是否已回复|回复内容
 */
int load_reviews(void) {
    FILE* fp = fopen("reviews.txt", "r");
    if (fp == NULL) {
        printf("[提示] 未找到 reviews.txt，首次运行将创建新文件。\n");
        return 0;
    }

    g_review_count = 0;
    char line[MAX_LINE_LEN];

    while (fgets(line, sizeof(line), fp) != NULL && g_review_count < MAX_REVIEWS) {
        int len = (int)strlen(line);
        if (len > 0 && line[len - 1] == '\n') line[len - 1] = '\0';

        Review* r = &g_reviews[g_review_count];
        memset(r, 0, sizeof(Review));

        char* token = strtok(line, "|");
        if (token == NULL) continue;
        r->product_id = atoi(token);

        token = strtok(NULL, "|");
        if (token == NULL) continue;
        r->order_id = atoi(token);

        token = strtok(NULL, "|");
        if (token == NULL) continue;
        strncpy(r->reviewer, token, MAX_NAME_LEN - 1);

        token = strtok(NULL, "|");
        if (token == NULL) continue;
        r->rating = atoi(token);

        token = strtok(NULL, "|");
        if (token != NULL) {
            strncpy(r->content, token, MAX_DESC_LEN - 1);
        }

        token = strtok(NULL, "|");
        if (token != NULL) {
            r->has_reply = atoi(token);
        }

        token = strtok(NULL, "|");
        if (token != NULL) {
            strncpy(r->reply, token, MAX_REPLY_LEN - 1);
        }

        g_review_count++;
    }

    fclose(fp);
    printf("[加载] 评价数据加载完成，共 %d 条记录。\n", g_review_count);
    return 1;
}

/**
 * 保存评价数据 reviews.txt
 * 格式: 商品ID|订单ID|评价者|评分|内容|是否已回复|回复内容
 */
int save_reviews(void) {
    FILE* fp = fopen("reviews.txt", "w");
    if (fp == NULL) {
        printf("[错误] 无法写入 reviews.txt！\n");
        return 0;
    }

    int i;
    for (i = 0; i < g_review_count; i++) {
        Review* r = &g_reviews[i];
        fprintf(fp, "%d|%d|%s|%d|%s|%d|%s\n",
                r->product_id, r->order_id, r->reviewer, r->rating,
                r->content, r->has_reply, r->reply);
    }

    fclose(fp);
    return 1;
}

/**
 * 加载购物车数据 carts.txt
 * 格式: 用户名 商品ID,数量 商品ID,数量 ...
 */
int load_carts(void) {
    FILE* fp = fopen("carts.txt", "r");
    if (fp == NULL) {
        return 0;
    }

    char line[MAX_LINE_LEN];

    while (fgets(line, sizeof(line), fp) != NULL) {
        int len = (int)strlen(line);
        if (len > 0 && line[len - 1] == '\n') line[len - 1] = '\0';

        char* token = strtok(line, " ");
        if (token == NULL) continue;

        int user_idx = find_user_by_name(token);
        if (user_idx < 0) continue;

        User* u = &g_users[user_idx];
        u->cart_count = 0;

        token = strtok(NULL, " ");
        while (token != NULL && u->cart_count < MAX_CART_ITEMS) {
            char* comma = strchr(token, ',');
            if (comma != NULL) {
                *comma = '\0';
                u->cart[u->cart_count].product_id = atoi(token);
                u->cart[u->cart_count].quantity = atoi(comma + 1);
                u->cart_count++;
            }
            token = strtok(NULL, " ");
        }
    }

    fclose(fp);
    return 1;
}

/**
 * 保存购物车数据 carts.txt
 * 格式: 用户名 商品ID,数量 商品ID,数量 ...
 */
int save_carts(void) {
    FILE* fp = fopen("carts.txt", "w");
    if (fp == NULL) {
        printf("[错误] 无法写入 carts.txt！\n");
        return 0;
    }

    int i;
    for (i = 0; i < g_user_count; i++) {
        User* u = &g_users[i];
        if (u->role != ROLE_BUYER) continue; /* 只保存买家购物车 */
        if (u->cart_count <= 0) continue;

        fprintf(fp, "%s", u->username);
        int j;
        for (j = 0; j < u->cart_count; j++) {
            fprintf(fp, " %d,%d", u->cart[j].product_id, u->cart[j].quantity);
        }
        fprintf(fp, "\n");
    }

    fclose(fp);
    return 1;
}

/**
 * 启动加载所有数据
 */
int load_all_data(void) {
    int ok = 1;
    ok = load_users() && ok;
    ok = load_products() && ok;
    ok = load_orders() && ok;
    ok = load_reviews() && ok;
    load_carts(); /* 购物车加载失败不视为严重错误 */
    return ok;
}

/**
 * 退出保存所有数据
 */
int save_all_data(void) {
    int ok = 1;
    ok = save_users() && ok;
    ok = save_products() && ok;
    ok = save_orders() && ok;
    ok = save_reviews() && ok;
    ok = save_carts() && ok;
    return ok;
}

/* ==============================
 * 注册登录模块实现 (auth)
 * ============================== */

/**
 * 用户注册
 * 输入用户名（查重）、密码（确认密码校验），
 * 选择角色（买/卖家），创建用户记录，
 * 默认余额0、积分0、等级1、经验0。
 * 注册成功后自动登录。
 */
void menu_register(void) {
    clear_screen();
    if (g_user_count >= MAX_USERS) {
        printf("\n[错误] 用户数已达上限，无法注册。\n");
        press_enter_to_continue();
        return;
    }

    printf("\n========== 用户注册 ==========\n");

    /* 新建用户并清零 */
    User* u = &g_users[g_user_count];
    memset(u, 0, sizeof(User));

    /* 输入用户名（查重） */
    while (1) {
        get_string_input("请输入用户名: ", u->username, MAX_NAME_LEN);
        if (strlen(u->username) == 0) {
            printf("用户名不能为空！\n");
            continue;
        }
        if (!is_username_unique(u->username)) {
            printf("用户名已存在，请更换！\n");
            continue;
        }
        break;
    }

    /* 输入密码（确认密码校验） */
    while (1) {
        char pwd[MAX_PWD_LEN], pwd_confirm[MAX_PWD_LEN];
        get_string_input("请输入密码: ", pwd, MAX_PWD_LEN);
        get_string_input("请再次输入密码: ", pwd_confirm, MAX_PWD_LEN);
        if (strcmp(pwd, pwd_confirm) != 0) {
            printf("两次密码不一致，请重新输入！\n");
            continue;
        }
        if (strlen(pwd) == 0) {
            printf("密码不能为空！\n");
            continue;
        }
        strncpy(u->password, pwd, MAX_PWD_LEN - 1);
        break;
    }

    /* 选择角色 */
    printf("\n选择身份:\n");
    printf("  0 - 买家\n");
    printf("  1 - 卖家\n");
    u->role = get_int_input("请选择 (0/1): ");
    if (u->role != ROLE_BUYER && u->role != ROLE_SELLER) {
        printf("无效选择，默认设为买家。\n");
        u->role = ROLE_BUYER;
    }

    /* 默认值 */
    u->balance = 0.0f;
    strcpy(u->address, "未设置");
    u->points = 0;
    u->level = 1;
    u->exp = 0;
    u->cart_count = 0;

    g_user_count++;
    g_current_user_index = g_user_count - 1; /* 注册成功自动登录 */

    /* 即时保存 */
    save_users();

    printf("\n[成功] 注册成功！已自动登录。\n");
    printf("用户名: %s  身份: %s\n",
           u->username, u->role == ROLE_SELLER ? "卖家" : "买家");
    press_enter_to_continue();
}

/**
 * 用户登录
 * 验证用户名和密码，设置全局当前用户标识。
 */
void menu_login(void) {
    clear_screen();
    if (g_current_user_index >= 0) {
        printf("\n[提示] 您已登录，请先退出当前账号。\n");
        press_enter_to_continue();
        return;
    }

    printf("\n========== 用户登录 ==========\n");

    char username[MAX_NAME_LEN];
    char password[MAX_PWD_LEN];

    get_string_input("用户名: ", username, MAX_NAME_LEN);
    get_string_input("密码: ", password, MAX_PWD_LEN);

    int idx = find_user_by_name(username);
    if (idx < 0) {
        printf("\n[错误] 用户名不存在！\n");
        press_enter_to_continue();
        return;
    }

    if (strcmp(g_users[idx].password, password) != 0) {
        printf("\n[错误] 密码错误！\n");
        press_enter_to_continue();
        return;
    }

    g_current_user_index = idx;
    printf("\n[成功] 登录成功！欢迎 %s (身份: %s)\n",
           g_users[idx].username,
           g_users[idx].role == ROLE_SELLER ? "卖家" : "买家");
    press_enter_to_continue();
}

/**
 * 用户登出
 * 清除当前用户标识，保存数据，返回主界面。
 */
void menu_logout(void) {
    clear_screen();
    if (g_current_user_index < 0) {
        printf("\n[提示] 当前未登录。\n");
        return;
    }

    printf("\n[提示] 用户 %s 已登出。\n",
           g_users[g_current_user_index].username);
    g_current_user_index = -1;

    /* 登出时保存所有数据 */
    save_all_data();
    press_enter_to_continue();
}

/* ==============================
 * 买家功能模块实现 (buyer)
 * ============================== */

/**
 * 买家主菜单
 */
void buyer_menu(void) {
    while (1) {
        if (g_current_user_index < 0) break;

        clear_screen();
        printf("========================================\n");
        printf("        买家菜单 -- %s\n", g_users[g_current_user_index].username);
        printf("========================================\n");
        printf("  1. 查看/维护个人信息\n");
        printf("  2. 浏览商品\n");
        printf("  3. 查看购物车\n");
        printf("  4. 购买商品（购物车结算）\n");
        printf("  5. 订单管理\n");
        printf("  6. 评价管理\n");
        printf("  7. 查看积分与等级\n");
        printf("  8. 退出登录\n");
        printf("========================================\n");

        int choice = get_int_input("请输入选项: ");

        switch (choice) {
            case 1: buyer_view_personal_info(); break;
            case 2: buyer_browse_products();    break;
            case 3: buyer_view_cart();          break;
            case 4: buyer_purchase_from_cart(); break;
            case 5: buyer_order_management();   break;
            case 6: buyer_review_menu();        break;
            case 7: buyer_view_points_and_level(); break;
            case 8: menu_logout();             return;
            default:
                printf("\n无效选项，请重新选择。\n");
                press_enter_to_continue();
                break;
        }
    }
}

/**
 * 买家个人信息维护子菜单
 * 功能：查看余额/积分/等级/地址，充值，修改地址
 */
void buyer_view_personal_info(void) {
    while (1) {
        User* u = &g_users[g_current_user_index];

        clear_screen();
        printf("\n========== 个人信息 ==========\n");
        printf("  用户名: %s\n", u->username);
        printf("  身份:   买家\n");
        printf("  余额:   %.2f 元\n", u->balance);
        printf("  积分:   %d\n", u->points);
        printf("  等级:   LV.%d\n", u->level);
        printf("  经验:   %d\n", u->exp);
        printf("  地址:   %s\n", u->address);
        printf("===============================\n");
        printf("  1. 充值\n");
        printf("  2. 修改收货地址\n");
        printf("  3. 返回\n");

        int choice = get_int_input("请选择: ");
        switch (choice) {
            case 1:
                buyer_recharge();
                break;
            case 2:
                buyer_change_address();
                break;
            case 3:
                return;
            default:
                printf("无效选项！\n");
                press_enter_to_continue();
                break;
        }
    }
}

/**
 * 买家充值
 */
void buyer_recharge(void) {
    clear_screen();
    User* u = &g_users[g_current_user_index];
    float amount = get_float_input("请输入充值金额（正数）: ");
    if (amount <= 0) {
        printf("[错误] 充值金额必须为正数！\n");
        press_enter_to_continue();
        return;
    }
    u->balance += amount;
    printf("[成功] 充值 %.2f 元，当前余额: %.2f 元\n", amount, u->balance);
    save_users(); /* 即时保存 */
    press_enter_to_continue();
}

/**
 * 买家修改收货地址
 */
void buyer_change_address(void) {
    clear_screen();
    User* u = &g_users[g_current_user_index];
    printf("当前地址: %s\n", u->address);
    get_string_input("请输入新地址: ", u->address, MAX_ADDR_LEN);
    printf("[成功] 地址已更新为: %s\n", u->address);
    save_users(); /* 即时保存 */
    press_enter_to_continue();
}

/**
 * 浏览商品
 * 展示所有在售商品列表，支持按分类筛选，
 * 可查看商品详情并加入购物车。
 */
void buyer_browse_products(void) {
    clear_screen();
    printf("\n========== 商品浏览 ==========\n");

    /* 收集所有分类 */
    char categories[MAX_PRODUCTS][MAX_CATEGORY_LEN];
    int cat_count = 0;
    int i, j;

    for (i = 0; i < g_product_count; i++) {
        Product* p = &g_products[i];
        if (!p->is_active) continue;

        /* 检查是否已记录此分类 */
        int found = 0;
        for (j = 0; j < cat_count; j++) {
            if (strcmp(categories[j], p->category) == 0) {
                found = 1;
                break;
            }
        }
        if (!found) {
            strncpy(categories[cat_count], p->category, MAX_CATEGORY_LEN - 1);
            cat_count++;
        }
    }

    printf("\n商品分类:\n");
    printf("  0 - 全部商品\n");
    for (i = 0; i < cat_count; i++) {
        printf("  %d - %s\n", i + 1, categories[i]);
    }

    int cat_choice = get_int_input("请选择分类: ");

    /* 筛选商品 */
    char* filter_cat = NULL;
    if (cat_choice > 0 && cat_choice <= cat_count) {
        filter_cat = categories[cat_choice - 1];
    }

    /* 显示筛选后的商品列表 */
    printf("\n------------------------------------------------------------\n");
    printf("%-10s %-20s %-10s %-8s %-6s %s\n",
           "商品ID", "名称", "分类", "单价", "库存", "状态");
    printf("------------------------------------------------------------\n");

    int shown = 0;
    int shown_ids[MAX_PRODUCTS]; /* 记录已显示的商品ID */

    for (i = 0; i < g_product_count; i++) {
        Product* p = &g_products[i];
        if (!p->is_active) continue;
        if (filter_cat != NULL && strcmp(p->category, filter_cat) != 0) continue;

        printf("%-10d %-20s %-10s %-8.2f %-6d %s\n",
               p->id, p->name, p->category, p->price, p->stock,
               p->is_active ? "在售" : "已下架");
        shown_ids[shown] = p->id;
        shown++;
    }

    if (shown == 0) {
        printf("(暂无商品)\n");
        press_enter_to_continue();
        return;
    }
    printf("------------------------------------------------------------\n");

    /* 查看详情或加入购物车 */
    int pid = get_int_input("\n输入商品ID查看详情/加入购物车 (输入0返回): ");
    if (pid == 0) return;

    int pidx = find_product_by_id(pid);
    if (pidx < 0 || !g_products[pidx].is_active) {
        printf("[错误] 商品不存在或已下架。\n");
        press_enter_to_continue();
        return;
    }

    Product* p = &g_products[pidx];
    printf("\n--- 商品详情 ---\n");
    printf("ID:    %d\n", p->id);
    printf("名称:  %s\n", p->name);
    printf("分类:  %s\n", p->category);
    printf("单价:  %.2f 元\n", p->price);
    printf("库存:  %d\n", p->stock);
    printf("销量:  %d\n", p->sales);
    printf("描述:  %s\n", p->description);
    printf("卖家:  %s\n", p->seller);

    /* 显示评价统计 */
    float avg = get_product_avg_rating(pid);
    int rcount = 0;
    for (i = 0; i < g_review_count; i++) {
        if (g_reviews[i].product_id == pid) rcount++;
    }
    if (rcount > 0) {
        printf("评价:  %.1f 分 (%d 条评价)\n", avg, rcount);
    } else {
        printf("评价:  暂无评价\n");
    }
    printf("-----------------\n");

    /* 加入购物车 */
    printf("\n是否加入购物车？(1=是 / 0=否): ");
    int add_choice = get_int_input("");
    if (add_choice != 1) return;

    int qty = get_int_input("请输入购买数量: ");
    if (qty <= 0) {
        printf("[错误] 数量必须为正数。\n");
        press_enter_to_continue();
        return;
    }
    if (qty > p->stock) {
        printf("[错误] 库存不足！当前库存: %d\n", p->stock);
        press_enter_to_continue();
        return;
    }

    /* 添加到购物车 */
    User* u = &g_users[g_current_user_index];
    if (u->cart_count >= MAX_CART_ITEMS) {
        printf("[错误] 购物车已满！\n");
        press_enter_to_continue();
        return;
    }

    /* 检查是否已在购物车中 */
    int cart_idx = -1;
    for (i = 0; i < u->cart_count; i++) {
        if (u->cart[i].product_id == pid) {
            cart_idx = i;
            break;
        }
    }

    if (cart_idx >= 0) {
        u->cart[cart_idx].quantity += qty;
    } else {
        u->cart[u->cart_count].product_id = pid;
        u->cart[u->cart_count].quantity = qty;
        u->cart_count++;
    }

    printf("[成功] 已将 %s ×%d 加入购物车。\n", p->name, qty);
    save_carts(); /* 即时保存 */
    press_enter_to_continue();
}

/**
 * 查看购物车
 * 显示购物车中的所有商品，可修改数量或删除，
 * 提供结算入口。
 */
void buyer_view_cart(void) {
    clear_screen();
    User* u = &g_users[g_current_user_index];

    printf("\n========== 购物车 ==========\n");

    if (u->cart_count == 0) {
        printf("购物车为空。\n");
        press_enter_to_continue();
        return;
    }

    float total = 0;
    int i;

    printf("------------------------------------------------------------\n");
    printf("%-4s %-10s %-20s %-8s %-6s %-8s %s\n",
           "序号", "商品ID", "名称", "单价", "数量", "小计", "状态");
    printf("------------------------------------------------------------\n");

    for (i = 0; i < u->cart_count; i++) {
        int pid = u->cart[i].product_id;
        int qty = u->cart[i].quantity;
        int pidx = find_product_by_id(pid);

        if (pidx >= 0 && g_products[pidx].is_active) {
            Product* p = &g_products[pidx];
            float subtotal = p->price * qty;
            total += subtotal;
            printf("%-4d %-10d %-20s %-8.2f %-6d %-8.2f %s\n",
                   i + 1, pid, p->name, p->price, qty, subtotal, "在售");
        } else if (pidx >= 0 && !g_products[pidx].is_active) {
            Product* p = &g_products[pidx];
            printf("%-4d %-10d %-20s %-8.2f %-6d %-8s %s\n",
                   i + 1, pid, p->name, p->price, qty, "--", "已下架");
        } else {
            printf("%-4d %-10d %-20s %-8s %-6d %-8s %s\n",
                   i + 1, pid, "(商品已删除)", "--", qty, "--", "无效");
        }
    }
    printf("------------------------------------------------------------\n");
    printf("商品总额: %.2f 元\n", total);

    printf("\n操作选项:\n");
    printf("  1. 修改数量\n");
    printf("  2. 删除商品\n");
    printf("  3. 结算购买\n");
    printf("  4. 返回\n");

    int choice = get_int_input("请选择: ");
    switch (choice) {
        case 1: {
            int idx = get_int_input("请输入要修改的商品序号: ");
            if (idx < 1 || idx > u->cart_count) {
                printf("[错误] 无效序号。\n");
                press_enter_to_continue();
                break;
            }
            int new_qty = get_int_input("请输入新数量: ");
            if (new_qty <= 0) {
                printf("[错误] 数量必须为正数。\n");
                press_enter_to_continue();
                break;
            }
            /* 检查库存 */
            int pidx = find_product_by_id(u->cart[idx - 1].product_id);
            if (pidx >= 0 && new_qty > g_products[pidx].stock) {
                printf("[错误] 库存不足！当前库存: %d\n", g_products[pidx].stock);
                press_enter_to_continue();
                break;
            }
            u->cart[idx - 1].quantity = new_qty;
            printf("[成功] 数量已更新。\n");
            save_carts();
            press_enter_to_continue();
            break;
        }
        case 2: {
            int idx = get_int_input("请输入要删除的商品序号: ");
            if (idx < 1 || idx > u->cart_count) {
                printf("[错误] 无效序号。\n");
                press_enter_to_continue();
                break;
            }
            /* 移除商品（将后续项前移） */
            for (i = idx - 1; i < u->cart_count - 1; i++) {
                u->cart[i] = u->cart[i + 1];
            }
            u->cart_count--;
            printf("[成功] 商品已从购物车移除。\n");
            save_carts();
            press_enter_to_continue();
            break;
        }
        case 3:
            buyer_purchase_from_cart(); /* 自带 press_enter_to_continue */
            break;
        case 4:
            return;
        default:
            printf("无效选项！\n");
            press_enter_to_continue();
            break;
    }
}

/**
 * 从购物车结算购买
 * 流程：验证购物车→计算总额→等级折扣→积分抵扣→支付→生成订单→更新库存
 */
void buyer_purchase_from_cart(void) {
    clear_screen();
    User* u = &g_users[g_current_user_index];

    if (u->cart_count == 0) {
        printf("\n[提示] 购物车为空，无法结算。\n");
        press_enter_to_continue();
        return;
    }

    /* 检查是否已设置收货地址 */
    if (strcmp(u->address, "未设置") == 0 || strlen(u->address) == 0) {
        printf("\n[错误] 请先在个人信息中设置收货地址后再进行购买。\n");
        press_enter_to_continue();
        return;
    }

    /* 验证购物车有效性 */
    int i;
    int valid_items[MAX_CART_ITEMS];
    int valid_count = 0;
    float raw_total = 0;

    printf("\n========== 结算 ==========\n");
    printf("验证购物车商品...\n");

    for (i = 0; i < u->cart_count; i++) {
        int pid = u->cart[i].product_id;
        int qty = u->cart[i].quantity;
        int pidx = find_product_by_id(pid);

        if (pidx < 0) {
            printf("  [警告] 商品ID %d 不存在，已跳过。\n", pid);
            continue;
        }

        Product* p = &g_products[pidx];
        if (!p->is_active) {
            printf("  [警告] 商品 %s 已下架，已跳过。\n", p->name);
            continue;
        }

        if (qty > p->stock) {
            printf("  [警告] 商品 %s 库存不足 (库存:%d, 需求:%d)，已跳过。\n",
                   p->name, p->stock, qty);
            continue;
        }

        valid_items[valid_count] = i;
        raw_total += p->price * qty;
        valid_count++;
    }

    if (valid_count == 0) {
        printf("[错误] 购物车中无有效商品可结算。\n");
        press_enter_to_continue();
        return;
    }

    printf("\n--- 订单确认 ---\n");
    printf("商品明细:\n");
    for (i = 0; i < valid_count; i++) {
        int ci = valid_items[i];
        int pid = u->cart[ci].product_id;
        int qty = u->cart[ci].quantity;
        int pidx = find_product_by_id(pid);
        Product* p = &g_products[pidx];
        printf("  %s ×%d  @ %.2f = %.2f\n",
               p->name, qty, p->price, p->price * qty);
    }
    printf("商品总额: %.2f 元\n", raw_total);

    /* 等级折扣 (先打折) */
    float discount = get_level_discount(u->level);
    float after_discount = raw_total * (1.0f - discount);
    if (discount > 0) {
        printf("等级折扣: LV.%d 享受 %.0f%% 优惠，折后 %.2f 元\n",
               u->level, discount * 100, after_discount);
    }

    /* 积分抵扣 (后抵扣) */
    float final_total = after_discount;
    int points_used = 0;
    if (u->points > 0) {
        printf("当前积分: %d (可抵扣 %.2f 元，最多抵扣至0元)\n",
               u->points, u->points * 0.1f);

        printf("是否使用积分抵扣？(1=是 / 0=否): ");
        int use_pts = get_int_input("");
        if (use_pts == 1) {
            int max_usable = (int)(final_total * 10); /* 最多抵扣全部 */
            if (max_usable > u->points) max_usable = u->points;
            printf("最多可使用 %d 积分 (抵扣 %.2f 元)\n",
                   max_usable, max_usable * 0.1f);
            points_used = get_int_input("请输入要使用的积分: ");
            if (points_used < 0) points_used = 0;
            if (points_used > max_usable) points_used = max_usable;

            float deduction = points_used * 0.1f;
            final_total -= deduction;
            if (final_total < 0) final_total = 0;
            printf("积分抵扣: %d 积分 = %.2f 元\n", points_used, deduction);
        }
    }

    printf("\n应支付: %.2f 元\n", final_total);
    printf("当前余额: %.2f 元\n", u->balance);

    if (final_total > u->balance) {
        printf("[错误] 余额不足！\n");
        press_enter_to_continue();
        return;
    }

    printf("\n确认支付？(1=确认 / 0=取消): ");
    int confirm = get_int_input("");
    if (confirm != 1) {
        printf("已取消支付。\n");
        press_enter_to_continue();
        return;
    }

    /* --- 执行支付 --- */
    if (g_order_count >= MAX_ORDERS) {
        printf("[错误] 订单数已达上限！\n");
        press_enter_to_continue();
        return;
    }

    /* 扣款 */
    u->balance -= final_total;
    /* 扣除积分 */
    u->points -= points_used;

    /* 积分和经验暂不发放，待买家确认收货后发放 */

    /* 创建订单 */
    Order* o = &g_orders[g_order_count];
    memset(o, 0, sizeof(Order));
    o->order_id = g_next_order_id++;
    strncpy(o->username, u->username, MAX_NAME_LEN - 1);
    o->status = ORDER_STATUS_PENDING;
    o->total = final_total;
    o->raw_total = raw_total;
    o->points_used = points_used;
    o->points_earned = 0;  /* 确认收货时发放 */
    o->exp_earned = 0;     /* 确认收货时发放 */
    get_current_time_str(o->timestamp, MAX_TIME_LEN);
    o->item_count = 0;

    for (i = 0; i < valid_count; i++) {
        int ci = valid_items[i];
        int pid = u->cart[ci].product_id;
        int qty = u->cart[ci].quantity;
        int pidx = find_product_by_id(pid);
        Product* p = &g_products[pidx];

        /* 更新库存和销量 */
        p->stock -= qty;
        p->sales += qty;

        /* 增加卖家余额 (按原价计算) */
        int seller_idx = find_user_by_name(p->seller);
        /* 实际支付给卖家的金额按 proportion */
        float proportion = (p->price * qty) / raw_total;
        float seller_income = final_total * proportion;
        if (seller_idx >= 0) {
            g_users[seller_idx].balance += seller_income;
        }

        /* 添加订单明细 */
        OrderItem* item = &o->items[o->item_count];
        item->product_id = pid;
        strncpy(item->product_name, p->name, MAX_NAME_LEN - 1);
        item->price = p->price;
        item->quantity = qty;
        item->reviewed = 0;
        o->item_count++;
    }

    g_order_count++;

    /* 清空购物车中已购买的商品 */
    /* 构建新的购物车（移除已购买项） */
    CartItem new_cart[MAX_CART_ITEMS];
    int new_count = 0;
    for (i = 0; i < u->cart_count; i++) {
        int is_purchased = 0;
        int j;
        for (j = 0; j < valid_count; j++) {
            if (valid_items[j] == i) {
                is_purchased = 1;
                break;
            }
        }
        if (!is_purchased) {
            new_cart[new_count] = u->cart[i];
            new_count++;
        }
    }
    for (i = 0; i < new_count; i++) {
        u->cart[i] = new_cart[i];
    }
    u->cart_count = new_count;

    /* 即时保存所有数据 */
    save_all_data();

    printf("\n========================================\n");
    printf("  [成功] 支付成功！\n");
    printf("  订单号: %d\n", o->order_id);
    printf("  支付金额: %.2f 元\n", final_total);
    printf("  使用积分: %d\n", points_used);
    printf("  提示: 积分和经验将在确认收货后发放\n");
    printf("  当前余额: %.2f 元\n", u->balance);
    printf("========================================\n");

    press_enter_to_continue();
}

/**
 * 订单管理子菜单
 */
void buyer_order_management(void) {
    while (1) {
        clear_screen();
        printf("\n========== 订单管理 ==========\n");
        printf("  1. 查看所有订单\n");
        printf("  2. 取消订单（待发货订单）\n");
        printf("  3. 确认收货（已发货订单）\n");
        printf("  4. 返回\n");

        int choice = get_int_input("请选择: ");
        switch (choice) {
            case 1: buyer_view_orders();     break;
            case 2: buyer_cancel_order();    break;
            case 3: buyer_confirm_receipt(); break;
            case 4: return;
            default:
                printf("无效选项！\n");
                press_enter_to_continue();
                break;
        }
    }
}

/**
 * 查看买家所有订单
 */
void buyer_view_orders(void) {
    clear_screen();
    User* u = &g_users[g_current_user_index];

    printf("\n========== 我的订单 ==========\n");

    int found = 0;
    int i;

    for (i = 0; i < g_order_count; i++) {
        Order* o = &g_orders[i];
        if (strcmp(o->username, u->username) != 0) continue;

        found = 1;
        const char* status_str;
        switch (o->status) {
            case ORDER_STATUS_PENDING:   status_str = "待发货"; break;
            case ORDER_STATUS_SHIPPED:   status_str = "已发货"; break;
            case ORDER_STATUS_RECEIVED:  status_str = "已收货"; break;
            case ORDER_STATUS_COMPLETED: status_str = "已完成"; break;
            case ORDER_STATUS_CANCELLED: status_str = "已取消"; break;
            default:                     status_str = "未知";   break;
        }

        printf("\n----------------------------------------\n");
        printf("订单号: %d  状态: %s  时间: %s\n",
               o->order_id, status_str, o->timestamp);
        printf("总额: %.2f 元\n", o->total);
        printf("商品明细:\n");
        int j;
        for (j = 0; j < o->item_count; j++) {
            OrderItem* item = &o->items[j];
            printf("  [%d] %s ×%d @ %.2f = %.2f  %s\n",
                   j + 1, item->product_name, item->quantity, item->price,
                   item->price * item->quantity,
                   item->reviewed ? "(已评价)" : "");
        }
    }

    if (!found) {
        printf("暂无订单。\n");
    }
    press_enter_to_continue();
}

/**
 * 取消订单（仅待发货状态可取消）
 */
void buyer_cancel_order(void) {
    clear_screen();
    User* u = &g_users[g_current_user_index];

    int oid = get_int_input("请输入要取消的订单号: ");
    int oidx = find_order_by_id(oid);

    if (oidx < 0) {
        printf("[错误] 订单不存在。\n");
        press_enter_to_continue();
        return;
    }

    Order* o = &g_orders[oidx];

    if (strcmp(o->username, u->username) != 0) {
        printf("[错误] 这不是您的订单。\n");
        press_enter_to_continue();
        return;
    }

    if (o->status != ORDER_STATUS_PENDING) {
        printf("[错误] 只有待发货的订单可以取消。当前状态: %d\n", o->status);
        press_enter_to_continue();
        return;
    }

    /* 取消：恢复库存，退款，恢复积分（积分/经验尚未发放，无需扣回） */
    int i;
    for (i = 0; i < o->item_count; i++) {
        int pidx = find_product_by_id(o->items[i].product_id);
        if (pidx >= 0) {
            g_products[pidx].stock += o->items[i].quantity;
            g_products[pidx].sales -= o->items[i].quantity;
            if (g_products[pidx].sales < 0) g_products[pidx].sales = 0;
        }
        /* 扣回卖家余额 (按商品原价比例计算) */
        int seller_idx = -1;
        if (pidx >= 0) {
            seller_idx = find_user_by_name(g_products[pidx].seller);
        }
        if (seller_idx >= 0 && o->raw_total > 0) {
            float proportion = (o->items[i].price * o->items[i].quantity) / o->raw_total;
            float seller_refund = o->total * proportion;
            g_users[seller_idx].balance -= seller_refund;
            if (g_users[seller_idx].balance < 0) g_users[seller_idx].balance = 0;
        }
    }

    /* 退款 + 恢复已使用的积分 */
    u->balance += o->total;
    u->points += o->points_used;

    o->status = ORDER_STATUS_CANCELLED;

    save_all_data();
    printf("[成功] 订单 %d 已取消，退款 %.2f 元，恢复 %d 积分。\n",
           oid, o->total, o->points_used);
    press_enter_to_continue();
}

/**
 * 确认收货（仅已发货状态可确认）
 * 确认收货后发放积分和经验（此时订单不可退货）
 */
void buyer_confirm_receipt(void) {
    clear_screen();
    User* u = &g_users[g_current_user_index];

    int oid = get_int_input("请输入要确认收货的订单号: ");
    int oidx = find_order_by_id(oid);

    if (oidx < 0) {
        printf("[错误] 订单不存在。\n");
        press_enter_to_continue();
        return;
    }

    Order* o = &g_orders[oidx];

    if (strcmp(o->username, u->username) != 0) {
        printf("[错误] 这不是您的订单。\n");
        press_enter_to_continue();
        return;
    }

    if (o->status != ORDER_STATUS_SHIPPED) {
        printf("[错误] 只有已发货的订单可以确认收货。当前状态: %d\n", o->status);
        press_enter_to_continue();
        return;
    }

    o->status = ORDER_STATUS_RECEIVED;

    /* 确认收货后发放积分和经验（此时不可退货） */
    int earned_points = calc_earned_points(o->raw_total);
    int earned_exp = calc_earned_exp(o->raw_total);
    u->points += earned_points;
    u->exp += earned_exp;
    o->points_earned = earned_points;
    o->exp_earned = earned_exp;

    /* 更新等级 */
    update_user_level(u);

    save_all_data();
    printf("[成功] 订单 %d 已确认收货！\n", oid);
    printf("  获得积分: %d\n", earned_points);
    printf("  获得经验: %d\n", earned_exp);
    printf("  当前等级: LV.%d\n", u->level);
    printf("  等待卖家确认完成订单。\n");
    press_enter_to_continue();
}

/* ==============================
 * 卖家功能模块实现 (seller)
 * ============================== */

/**
 * 卖家主菜单
 */
void seller_menu(void) {
    while (1) {
        if (g_current_user_index < 0) break;

        clear_screen();
        printf("========================================\n");
        printf("        卖家菜单 -- %s\n", g_users[g_current_user_index].username);
        printf("========================================\n");
        printf("  1. 发布商品\n");
        printf("  2. 维护商品（修改/下架）\n");
        printf("  3. 查看店铺订单\n");
        printf("  4. 维护订单物流\n");
        printf("  5. 回复评价\n");
        printf("  6. 退出登录\n");
        printf("========================================\n");

        int choice = get_int_input("请输入选项: ");

        switch (choice) {
            case 1: seller_publish_product();  break;
            case 2: seller_manage_products();  break;
            case 3: seller_view_orders();      break;
            case 4: seller_update_order_status(); break;
            case 5: seller_reply_review();     break;
            case 6: menu_logout();            return;
            default:
                printf("\n无效选项，请重新选择。\n");
                press_enter_to_continue();
                break;
        }
    }
}

/**
 * 发布商品
 * 填写商品所有信息，自动生成8位ID。
 */
void seller_publish_product(void) {
    clear_screen();
    if (g_product_count >= MAX_PRODUCTS) {
        printf("\n[错误] 商品数已达上限。\n");
        press_enter_to_continue();
        return;
    }

    User* u = &g_users[g_current_user_index];

    printf("\n========== 发布商品 ==========\n");

    Product* p = &g_products[g_product_count];
    memset(p, 0, sizeof(Product));

    p->id = generate_random_id();

    get_string_input("商品名称: ", p->name, MAX_NAME_LEN);
    if (strlen(p->name) == 0) {
        printf("[错误] 商品名称不能为空！\n");
        press_enter_to_continue();
        return;
    }

    /* 分类选择：预定义选项 + 自定义 */
    printf("\n商品分类:\n");
    int ci;
    for (ci = 0; ci < CATEGORY_COUNT; ci++) {
        printf("  %d. %s\n", ci + 1, g_categories[ci]);
    }
    printf("  %d. 自定义输入\n", CATEGORY_COUNT + 1);
    int cat_choice = get_int_input("请选择分类: ");
    if (cat_choice >= 1 && cat_choice <= CATEGORY_COUNT) {
        strncpy(p->category, g_categories[cat_choice - 1], MAX_CATEGORY_LEN - 1);
    } else if (cat_choice == CATEGORY_COUNT + 1) {
        get_string_input("请输入自定义分类: ", p->category, MAX_CATEGORY_LEN);
        if (strlen(p->category) == 0) {
            strcpy(p->category, "other");
        }
    } else {
        strcpy(p->category, "other");
    }

    p->price = get_float_input("商品单价: ");
    if (p->price <= 0) {
        printf("[错误] 单价必须为正数！\n");
        press_enter_to_continue();
        return;
    }

    p->stock = get_int_input("库存数量: ");
    if (p->stock < 0) {
        printf("[错误] 库存不能为负数！\n");
        press_enter_to_continue();
        return;
    }

    get_string_input("商品描述: ", p->description, MAX_DESC_LEN);
    p->sales = 0;
    p->is_active = 1;
    strncpy(p->seller, u->username, MAX_NAME_LEN - 1);

    g_product_count++;

    /* 即时保存 */
    save_products();

    printf("\n[成功] 商品发布成功！\n");
    printf("  商品ID: %d\n", p->id);
    printf("  名称:   %s\n", p->name);
    printf("  分类:   %s\n", p->category);
    printf("  单价:   %.2f\n", p->price);
    printf("  库存:   %d\n", p->stock);
    press_enter_to_continue();
}

/**
 * 维护商品子菜单
 */
void seller_manage_products(void) {
    while (1) {
        clear_screen();
        printf("\n========== 维护商品 ==========\n");
        printf("  1. 修改商品信息\n");
        printf("  2. 下架商品\n");
        printf("  3. 返回\n");

        int choice = get_int_input("请选择: ");
        switch (choice) {
            case 1: seller_edit_product();   break;
            case 2: seller_delist_product(); break;
            case 3: return;
            default:
                printf("无效选项！\n");
                press_enter_to_continue();
                break;
        }
    }
}

/**
 * 修改商品信息
 * 列出当前卖家的所有商品，选择后修改。
 * 注意：已支付订单中的商品信息不受影响（快照），
 * 购物车中的商品信息会反映最新变化。
 */
void seller_edit_product(void) {
    clear_screen();
    User* u = &g_users[g_current_user_index];

    printf("\n========== 我的商品 ==========\n");
    printf("%-10s %-20s %-10s %-8s %-6s %s\n",
           "商品ID", "名称", "分类", "单价", "库存", "状态");

    int i, shown = 0;
    for (i = 0; i < g_product_count; i++) {
        Product* p = &g_products[i];
        if (strcmp(p->seller, u->username) != 0) continue;
        printf("%-10d %-20s %-10s %-8.2f %-6d %s\n",
               p->id, p->name, p->category, p->price, p->stock,
               p->is_active ? "在售" : "已下架");
        shown++;
    }

    if (shown == 0) {
        printf("(暂无商品)\n");
        press_enter_to_continue();
        return;
    }

    int pid = get_int_input("\n请输入要修改的商品ID (0返回): ");
    if (pid == 0) return;

    int pidx = find_product_by_id(pid);
    if (pidx < 0) {
        printf("[错误] 商品不存在。\n");
        press_enter_to_continue();
        return;
    }

    Product* p = &g_products[pidx];
    if (strcmp(p->seller, u->username) != 0) {
        printf("[错误] 这不是您的商品！\n");
        press_enter_to_continue();
        return;
    }

    printf("\n--- 修改商品 (输入0保留原值) ---\n");

    char input[MAX_DESC_LEN];

    get_string_input("新名称: ", input, MAX_NAME_LEN);
    if (strlen(input) > 0 && strcmp(input, "0") != 0) {
        strncpy(p->name, input, MAX_NAME_LEN - 1);
    }

    printf("\n新分类 (当前: %s):\n", p->category);
    printf("  0. 保留原分类\n");
    int ci;
    for (ci = 0; ci < CATEGORY_COUNT; ci++) {
        printf("  %d. %s\n", ci + 1, g_categories[ci]);
    }
    printf("  %d. 自定义输入\n", CATEGORY_COUNT + 1);
    int cat_choice = get_int_input("请选择: ");
    if (cat_choice >= 1 && cat_choice <= CATEGORY_COUNT) {
        strncpy(p->category, g_categories[cat_choice - 1], MAX_CATEGORY_LEN - 1);
    } else if (cat_choice == CATEGORY_COUNT + 1) {
        get_string_input("请输入自定义分类: ", input, MAX_CATEGORY_LEN);
        if (strlen(input) > 0) {
            strncpy(p->category, input, MAX_CATEGORY_LEN - 1);
        }
    }

    float new_price = get_float_input("新单价: ");
    if (new_price > 0) {
        p->price = new_price;
    }

    int new_stock = get_int_input("新库存: ");
    if (new_stock >= 0) {
        p->stock = new_stock;
    }

    get_string_input("新描述: ", input, MAX_DESC_LEN);
    if (strlen(input) > 0 && strcmp(input, "0") != 0) {
        strncpy(p->description, input, MAX_DESC_LEN - 1);
    }

    save_products();
    printf("[成功] 商品信息已更新。\n");
    press_enter_to_continue();
}

/**
 * 下架商品
 * 下架后买家购物车中对应商品显示为"已下架"，无法购买。
 */
void seller_delist_product(void) {
    clear_screen();
    User* u = &g_users[g_current_user_index];

    printf("\n========== 下架商品 ==========\n");
    printf("%-10s %-20s %s\n", "商品ID", "名称", "状态");

    int i;
    for (i = 0; i < g_product_count; i++) {
        Product* p = &g_products[i];
        if (strcmp(p->seller, u->username) != 0) continue;
        if (!p->is_active) continue; /* 只显示在售的 */
        printf("%-10d %-20s %s\n", p->id, p->name, "在售");
    }

    int pid = get_int_input("\n请输入要下架的商品ID (0返回): ");
    if (pid == 0) return;

    int pidx = find_product_by_id(pid);
    if (pidx < 0) {
        printf("[错误] 商品不存在。\n");
        press_enter_to_continue();
        return;
    }

    Product* p = &g_products[pidx];
    if (strcmp(p->seller, u->username) != 0) {
        printf("[错误] 这不是您的商品！\n");
        press_enter_to_continue();
        return;
    }

    if (!p->is_active) {
        printf("[提示] 该商品已经下架。\n");
        press_enter_to_continue();
        return;
    }

    printf("确认下架 %s？(1=确认 / 0=取消): ", p->name);
    int confirm = get_int_input("");
    if (confirm != 1) {
        printf("已取消。\n");
        press_enter_to_continue();
        return;
    }

    p->is_active = 0;
    save_products();
    printf("[成功] 商品 %s 已下架。\n", p->name);

    /* 提示：购物车中对应商品将显示为已下架 */
    printf("[提示] 买家购物车中的此商品将显示为\"已下架\"状态。\n");
    press_enter_to_continue();
}

/**
 * 查看店铺订单
 * 显示包含当前卖家商品的订单。
 */
void seller_view_orders(void) {
    clear_screen();
    User* u = &g_users[g_current_user_index];

    printf("\n========== 店铺订单 ==========\n");

    int found = 0;
    int i, j;

    for (i = 0; i < g_order_count; i++) {
        Order* o = &g_orders[i];

        /* 检查订单中是否包含该卖家的商品 */
        int has_mine = 0;
        for (j = 0; j < o->item_count; j++) {
            int pidx = find_product_by_id(o->items[j].product_id);
            if (pidx >= 0 && strcmp(g_products[pidx].seller, u->username) == 0) {
                has_mine = 1;
                break;
            }
        }

        if (!has_mine) continue;

        found = 1;
        const char* status_str;
        switch (o->status) {
            case ORDER_STATUS_PENDING:   status_str = "待发货"; break;
            case ORDER_STATUS_SHIPPED:   status_str = "已发货"; break;
            case ORDER_STATUS_RECEIVED:  status_str = "已收货"; break;
            case ORDER_STATUS_COMPLETED: status_str = "已完成"; break;
            case ORDER_STATUS_CANCELLED: status_str = "已取消"; break;
            default:                     status_str = "未知";   break;
        }

        printf("\n----------------------------------------\n");
        printf("订单号: %d  买家: %s  状态: %s  时间: %s\n",
               o->order_id, o->username, status_str, o->timestamp);
        printf("总额: %.2f 元\n", o->total);
        printf("商品明细（仅显示本店商品）:\n");
        for (j = 0; j < o->item_count; j++) {
            int pidx = find_product_by_id(o->items[j].product_id);
            if (pidx >= 0 && strcmp(g_products[pidx].seller, u->username) == 0) {
                OrderItem* item = &o->items[j];
                printf("  %s ×%d @ %.2f\n",
                       item->product_name, item->quantity, item->price);
            }
        }
    }

    if (!found) {
        printf("暂无订单。\n");
    }
    press_enter_to_continue();
}

/**
 * 维护订单物流状态
 * 订单流程：待发货 → 已发货(卖家) → 已收货(买家) → 已完成(卖家)
 * 卖家可操作：待发货→已发货（发货），已收货→已完成（确认完成）
 */
void seller_update_order_status(void) {
    clear_screen();
    User* u = &g_users[g_current_user_index];

    int oid = get_int_input("请输入要处理的订单号: ");
    int oidx = find_order_by_id(oid);

    if (oidx < 0) {
        printf("[错误] 订单不存在。\n");
        press_enter_to_continue();
        return;
    }

    Order* o = &g_orders[oidx];

    /* 验证该订单包含该卖家的商品 */
    int has_mine = 0;
    int i;
    for (i = 0; i < o->item_count; i++) {
        int pidx = find_product_by_id(o->items[i].product_id);
        if (pidx >= 0 && strcmp(g_products[pidx].seller, u->username) == 0) {
            has_mine = 1;
            break;
        }
    }

    if (!has_mine) {
        printf("[错误] 该订单不包含您的商品。\n");
        press_enter_to_continue();
        return;
    }

    const char* status_str;
    switch (o->status) {
        case ORDER_STATUS_PENDING:   status_str = "待发货"; break;
        case ORDER_STATUS_SHIPPED:   status_str = "已发货"; break;
        case ORDER_STATUS_RECEIVED:  status_str = "已收货"; break;
        case ORDER_STATUS_COMPLETED: status_str = "已完成"; break;
        case ORDER_STATUS_CANCELLED: status_str = "已取消"; break;
        default:                     status_str = "未知";   break;
    }

    printf("当前状态: %s\n", status_str);

    if (o->status == ORDER_STATUS_CANCELLED) {
        printf("[错误] 已取消的订单无法修改状态。\n");
        press_enter_to_continue();
        return;
    }

    if (o->status == ORDER_STATUS_COMPLETED) {
        printf("[提示] 该订单已完成，无需处理。\n");
        press_enter_to_continue();
        return;
    }

    if (o->status == ORDER_STATUS_SHIPPED) {
        printf("[提示] 请等待买家确认收货后再完成订单。\n");
        press_enter_to_continue();
        return;
    }

    printf("\n可选操作:\n");
    if (o->status == ORDER_STATUS_PENDING) {
        printf("  1. 发货\n");
    }
    if (o->status == ORDER_STATUS_RECEIVED) {
        printf("  2. 确认完成订单\n");
    }
    printf("  0. 返回\n");

    int choice = get_int_input("请选择: ");

    if (o->status == ORDER_STATUS_PENDING && choice == 1) {
        o->status = ORDER_STATUS_SHIPPED;
        printf("[成功] 订单 %d 已发货。\n", oid);
    } else if (o->status == ORDER_STATUS_RECEIVED && choice == 2) {
        o->status = ORDER_STATUS_COMPLETED;
        printf("[成功] 订单 %d 已完成。\n", oid);
    } else {
        printf("操作取消。\n");
    }

    save_orders(); /* 即时保存 */
    press_enter_to_continue();
}

/* ==============================
 * 评价模块实现 (review)
 * ============================== */

/**
 * 买家评价管理子菜单
 */
void buyer_review_menu(void) {
    while (1) {
        clear_screen();
        printf("\n========== 评价管理 ==========\n");
        printf("  1. 发表评价\n");
        printf("  2. 查看商品评价\n");
        printf("  3. 删除我的评价\n");
        printf("  4. 返回\n");

        int choice = get_int_input("请选择: ");
        switch (choice) {
            case 1: buyer_post_review();         break;
            case 2: buyer_view_product_reviews(); break;
            case 3: buyer_delete_review();       break;
            case 4: return;
            default:
                printf("无效选项！\n");
                press_enter_to_continue();
                break;
        }
    }
}

/**
 * 发表评价
 * 仅可对"已完成"状态且未评价过的订单商品进行评价。
 * 1~5星打分，评语可为空（显示为"空"）。
 * 每笔订单的每个商品只能评价一次。
 */
void buyer_post_review(void) {
    clear_screen();
    User* u = &g_users[g_current_user_index];

    if (g_review_count >= MAX_REVIEWS) {
        printf("\n[错误] 评价数已达上限。\n");
        press_enter_to_continue();
        return;
    }

    printf("\n========== 发表评价 ==========\n");

    /* 列出已完成订单中未评价的商品 */
    printf("可评价的商品:\n");

    int i, j;
    int shown = 0;
    int candidate_orders[MAX_ORDERS];
    int candidate_items[MAX_ORDERS];
    int candidate_count = 0;

    for (i = 0; i < g_order_count; i++) {
        Order* o = &g_orders[i];
        if (strcmp(o->username, u->username) != 0) continue;
        if (o->status != ORDER_STATUS_COMPLETED) continue;

        for (j = 0; j < o->item_count; j++) {
            if (o->items[j].reviewed) continue;
            candidate_orders[candidate_count] = i;
            candidate_items[candidate_count] = j;
            candidate_count++;
            printf("  [%d] 订单%d - %s (%.2f元)\n",
                   candidate_count, o->order_id,
                   o->items[j].product_name, o->items[j].price);
            shown++;
        }
    }

    if (!shown) {
        printf("(暂无可评价的商品)\n");
        printf("[提示] 只有已确认收货且未评价的订单商品才能评价。\n");
        press_enter_to_continue();
        return;
    }

    int sel = get_int_input("\n请选择 (0返回): ");
    if (sel <= 0 || sel > candidate_count) return;

    int oidx = candidate_orders[sel - 1];
    int iidx = candidate_items[sel - 1];
    Order* o = &g_orders[oidx];
    OrderItem* item = &o->items[iidx];

    /* 评分 */
    int rating;
    while (1) {
        rating = get_int_input("评分 (1~5星): ");
        if (rating >= 1 && rating <= 5) break;
        printf("评分必须在1~5之间！\n");
    }

    /* 评语 */
    char content[MAX_DESC_LEN];
    get_string_input("评语 (可为空): ", content, MAX_DESC_LEN);
    if (strlen(content) == 0) {
        strcpy(content, "空");
    }

    /* 创建评价 */
    Review* r = &g_reviews[g_review_count];
    memset(r, 0, sizeof(Review));
    r->product_id = item->product_id;
    r->order_id = o->order_id;
    strncpy(r->reviewer, u->username, MAX_NAME_LEN - 1);
    r->rating = rating;
    strncpy(r->content, content, MAX_DESC_LEN - 1);
    r->has_reply = 0;
    r->reply[0] = '\0';

    g_review_count++;

    /* 标记订单项已评价 */
    item->reviewed = 1;

    save_reviews();
    save_orders();

    printf("[成功] 评价发表成功！\n");
    press_enter_to_continue();
}

/**
 * 查看商品评价
 * 展示该商品的所有评价及平均评分。
 */
void buyer_view_product_reviews(void) {
    clear_screen();
    int pid = get_int_input("请输入商品ID: ");
    display_reviews_for_product(pid);
    press_enter_to_continue();
}

/**
 * 计算商品平均评分
 */
float get_product_avg_rating(int product_id) {
    int i;
    float sum = 0;
    int count = 0;

    for (i = 0; i < g_review_count; i++) {
        if (g_reviews[i].product_id == product_id) {
            sum += (float)g_reviews[i].rating;
            count++;
        }
    }

    if (count == 0) return 0.0f;
    return sum / (float)count;
}

/**
 * 显示某商品的所有评价
 */
void display_reviews_for_product(int product_id) {
    int pidx = find_product_by_id(product_id);

    printf("\n========== 商品评价 ==========\n");
    if (pidx >= 0) {
        printf("商品: %s\n", g_products[pidx].name);
    }
    printf("商品ID: %d\n", product_id);

    float avg = get_product_avg_rating(product_id);
    int i;
    int count = 0;
    for (i = 0; i < g_review_count; i++) {
        if (g_reviews[i].product_id == product_id) count++;
    }
    printf("平均评分: %.1f 分 (%d 条评价)\n", avg, count);
    printf("----------------------------------------\n");

    if (count == 0) {
        printf("暂无评价。\n");
        return;
    }

    for (i = 0; i < g_review_count; i++) {
        if (g_reviews[i].product_id != product_id) continue;
        Review* r = &g_reviews[i];
        printf("\n评价者: %s\n", r->reviewer);
        printf("评分:   ");
        int j;
        for (j = 0; j < r->rating; j++) printf("★");
        for (j = r->rating; j < 5; j++) printf("☆");
        printf(" (%d/5)\n", r->rating);
        printf("评语:   %s\n", r->content);
        if (r->has_reply) {
            printf("卖家回复: %s\n", r->reply);
        }
    }
}

/**
 * 删除自己的评价
 */
void buyer_delete_review(void) {
    clear_screen();
    User* u = &g_users[g_current_user_index];

    printf("\n========== 我的评价 ==========\n");

    int i;
    int shown = 0;
    int review_indices[MAX_REVIEWS];

    for (i = 0; i < g_review_count; i++) {
        if (strcmp(g_reviews[i].reviewer, u->username) == 0) {
            review_indices[shown] = i;
            shown++;
            printf("  [%d] 商品ID:%d  评分:%d/5  评语:%s\n",
                   shown, g_reviews[i].product_id,
                   g_reviews[i].rating, g_reviews[i].content);
        }
    }

    if (shown == 0) {
        printf("您还没有发表过评价。\n");
        press_enter_to_continue();
        return;
    }

    int sel = get_int_input("请选择要删除的评价 (0返回): ");
    if (sel <= 0 || sel > shown) return;

    int ridx = review_indices[sel - 1];

    printf("确认删除？(1=确认 / 0=取消): ");
    int confirm = get_int_input("");
    if (confirm != 1) {
        printf("已取消。\n");
        press_enter_to_continue();
        return;
    }

    /* 恢复对应订单项的reviewed标记 */
    int oid = g_reviews[ridx].order_id;
    int oidx = find_order_by_id(oid);
    if (oidx >= 0) {
        int j;
        for (j = 0; j < g_orders[oidx].item_count; j++) {
            if (g_orders[oidx].items[j].product_id == g_reviews[ridx].product_id) {
                g_orders[oidx].items[j].reviewed = 0;
                break;
            }
        }
    }

    /* 移除评价（前移后续项） */
    for (i = ridx; i < g_review_count - 1; i++) {
        g_reviews[i] = g_reviews[i + 1];
    }
    g_review_count--;

    save_reviews();
    save_orders();
    printf("[成功] 评价已删除。\n");
    press_enter_to_continue();
}

/**
 * 卖家回复评价
 * 卖家可对自己商品的评价进行回复。
 */
void seller_reply_review(void) {
    clear_screen();
    User* u = &g_users[g_current_user_index];

    printf("\n========== 回复评价 ==========\n");

    /* 列出该卖家的所有商品 */
    printf("您的商品:\n");
    int i;
    int my_products[MAX_PRODUCTS];
    int my_count = 0;

    for (i = 0; i < g_product_count; i++) {
        if (strcmp(g_products[i].seller, u->username) == 0) {
            my_products[my_count] = g_products[i].id;
            my_count++;
            printf("  %d - %s\n", g_products[i].id, g_products[i].name);
        }
    }

    if (my_count == 0) {
        printf("您还没有发布商品。\n");
        press_enter_to_continue();
        return;
    }

    int pid = get_int_input("\n请输入要查看评价的商品ID: ");
    display_reviews_for_product(pid);

    /* 收集该商品属于当前卖家的评价 */
    int review_indices[MAX_REVIEWS];
    int review_count = 0;

    for (i = 0; i < g_review_count; i++) {
        if (g_reviews[i].product_id == pid) {
            /* 验证此商品属于该卖家 */
            int pidx = find_product_by_id(pid);
            if (pidx >= 0 && strcmp(g_products[pidx].seller, u->username) == 0) {
                review_indices[review_count] = i;
                review_count++;
            }
        }
    }

    if (review_count == 0) {
        printf("该商品暂无评价。\n");
        press_enter_to_continue();
        return;
    }

    printf("\n请选择要回复的评价 (1~%d, 0返回): ", review_count);
    int sel = get_int_input("");
    if (sel <= 0 || sel > review_count) return;

    int ridx = review_indices[sel - 1];
    Review* r = &g_reviews[ridx];

    printf("回复评价:\n");
    printf("  评价者: %s  评分: %d/5\n", r->reviewer, r->rating);
    printf("  评语: %s\n", r->content);
    if (r->has_reply) {
        printf("  当前回复: %s\n", r->reply);
    }

    get_string_input("请输入回复内容: ", r->reply, MAX_REPLY_LEN);
    r->has_reply = 1;

    save_reviews();
    printf("[成功] 回复成功！\n");
    press_enter_to_continue();
}

/* ==============================
 * 积分模块实现 (points)
 * ============================== */

/**
 * 计算购物应获得积分
 * 公式：每消费10元获得1积分
 */
int calc_earned_points(float amount) {
    if (amount <= 0) return 0;
    return (int)(amount / 10.0f);
}

/**
 * 计算积分可抵扣金额
 * 1积分 = 0.1元，最多抵扣至订单金额为0。
 * 返回实际抵扣的积分数量。
 */
int calc_points_deduction(int points, float order_total) {
    float max_deduction = order_total;
    int max_points = (int)(max_deduction * 10.0f);
    if (max_points > points) max_points = points;
    return max_points;
}

/**
 * 查看积分与等级
 */
void buyer_view_points_and_level(void) {
    clear_screen();
    User* u = &g_users[g_current_user_index];

    printf("\n========== 积分与等级 ==========\n");
    printf("  当前积分: %d\n", u->points);
    printf("  积分价值: %.2f 元 (1积分 = 0.1元)\n", u->points * 0.1f);
    printf("  积分规则: 每消费10元获得1积分\n");
    printf("  使用规则: 下单时可使用积分抵扣，最多抵扣至0元\n");
    printf("\n");
    printf("  当前等级: LV.%d\n", u->level);
    printf("  当前经验: %d\n", u->exp);

    float discount = get_level_discount(u->level);
    printf("  等级折扣: %.0f%%\n", discount * 100);

    /* 显示下一级信息 */
    int next_exp = 0;
    switch (u->level) {
        case 1: next_exp = LEVEL_2_EXP; break;
        case 2: next_exp = LEVEL_3_EXP; break;
        case 3: next_exp = LEVEL_4_EXP; break;
        case 4: next_exp = LEVEL_5_EXP; break;
        default: next_exp = -1; break;
    }

    if (next_exp > 0) {
        printf("  下一级所需经验: %d (还需 %d)\n", next_exp, next_exp - u->exp);
    } else {
        printf("  已达最高等级！\n");
    }

    printf("===============================\n");
    press_enter_to_continue();
}

/* ==============================
 * 等级模块实现 (level)
 * ============================== */

/**
 * 计算购物应获得经验
 * 公式：每消费1元获得1经验
 */
int calc_earned_exp(float amount) {
    if (amount <= 0) return 0;
    return (int)amount;
}

/**
 * 根据经验值更新用户等级
 *
 * 等级规则：
 *   LV.1: 0 ~ 99 经验    (0% 折扣)
 *   LV.2: 100 ~ 299 经验  (2% 折扣)
 *   LV.3: 300 ~ 599 经验  (5% 折扣)
 *   LV.4: 600 ~ 999 经验  (8% 折扣)
 *   LV.5: 1000+ 经验      (10% 折扣)
 */
void update_user_level(User* user) {
    if (user->exp >= LEVEL_5_EXP) {
        user->level = 5;
    } else if (user->exp >= LEVEL_4_EXP) {
        user->level = 4;
    } else if (user->exp >= LEVEL_3_EXP) {
        user->level = 3;
    } else if (user->exp >= LEVEL_2_EXP) {
        user->level = 2;
    } else {
        user->level = 1;
    }
}

/**
 * 获取等级折扣率
 *
 * 折扣规则：
 *   LV.1: 0%
 *   LV.2: 2%  (0.02)
 *   LV.3: 5%  (0.05)
 *   LV.4: 8%  (0.08)
 *   LV.5: 10% (0.10)
 */
float get_level_discount(int level) {
    switch (level) {
        case 1:  return 0.00f;
        case 2:  return 0.02f;
        case 3:  return 0.05f;
        case 4:  return 0.08f;
        case 5:  return 0.10f;
        default: return 0.00f;
    }
}

/* ==============================
 * 主菜单实现
 * ============================== */

/**
 * 主菜单
 * 顶层入口，根据登录状态和角色分发到不同子菜单。
 */
void main_menu(void) {
    while (1) {
        clear_screen();
        printf("╔══════════════════════════════════╗\n");
        printf("║      简易电商平台 (MyShop)       ║\n");
        printf("╠══════════════════════════════════╣\n");

        if (g_current_user_index >= 0) {
            User* u = &g_users[g_current_user_index];
            printf("║  当前用户: %-22s ║\n", u->username);
            printf("║  身份: %-26s ║\n",
                   u->role == ROLE_SELLER ? "卖家" : "买家");
            printf("╠══════════════════════════════════╣\n");
            printf("║  1. 进入功能菜单                 ║\n");
            printf("║  2. 退出登录                     ║\n");
            printf("║  3. 退出系统                     ║\n");
        } else {
            printf("║  1. 用户注册                     ║\n");
            printf("║  2. 用户登录                     ║\n");
            printf("║  3. 退出系统                     ║\n");
        }

        printf("╚══════════════════════════════════╝\n");

        int choice = get_int_input("请输入选项: ");

        if (g_current_user_index >= 0) {
            /* 已登录状态 */
            switch (choice) {
                case 1:
                    /* 进入角色对应菜单 */
                    if (g_users[g_current_user_index].role == ROLE_SELLER) {
                        seller_menu();
                    } else {
                        buyer_menu();
                    }
                    break;
                case 2:
                    menu_logout();
                    break;
                case 3:
                    printf("\n正在保存数据...\n");
                    save_all_data();
                    printf("感谢使用，再见！\n");
                    return;
                default:
                    printf("\n无效选项，请重新选择。\n");
                    break;
            }
        } else {
            /* 未登录状态 */
            switch (choice) {
                case 1:
                    menu_register();
                    break;
                case 2:
                    menu_login();
                    break;
                case 3:
                    printf("\n正在保存数据...\n");
                    save_all_data();
                    printf("感谢使用，再见！\n");
                    return;
                default:
                    printf("\n无效选项，请重新选择。\n");
                    break;
            }
        }
    }
}

/* ==============================
 * 程序入口
 * ============================== */
int main(void) {
    /* 设置控制台编码（Windows下支持中文） */
    #ifdef _WIN32
        system("chcp 65001 > nul");
    #endif

    printf("╔══════════════════════════════════╗\n");
    printf("║      简易电商平台 v1.0          ║\n");
    printf("║    C语言风格 · 模块化设计       ║\n");
    printf("╚══════════════════════════════════╝\n\n");

    printf("正在初始化系统...\n");

    /* 启动加载所有数据 */
    load_all_data();

    printf("初始化完成！\n");

    /* 进入主菜单循环 */
    main_menu();

    return 0;
}
