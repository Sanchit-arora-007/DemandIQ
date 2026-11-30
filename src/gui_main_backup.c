#include <gtk/gtk.h>
#include <cairo.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "product.h"

#define PRODUCTS_FILE "data/products.csv"
#define SALES_FILE "data/sales.csv"

enum { C_ID, C_NAME, C_PRICE, C_STOCK, C_ORDER, C_DEMAND, C_LEAD, C_STATUS, C_COUNT };
static ProductCollection products;
static SalesHistoryCollection sales;
static GtkWidget *window, *stack, *page_title, *page_subtitle, *crumb, *inventory_tree, *search_entry;
static GtkListStore *inventory_model;
static const char *css =
"* { font-family: 'Inter','Segoe UI',sans-serif; }"
"window { background:#080C13; color:#EAF0F8; }"
".sidebar { background:#0B121D; border-right:1px solid #1D2A3B; }"
".brand { color:#F5F8FE; font-size:21px; font-weight:850; letter-spacing:-.8px; }"
".brandmark { background:#3478F6; color:white; border-radius:10px; padding:6px 10px; font-weight:900; }"
".micro { color:#667B97; font-size:9px; font-weight:800; letter-spacing:1.8px; }"
".nav { background:transparent; color:#899BB2; border:1px solid transparent; border-radius:9px; padding:12px 13px; font-size:12px; font-weight:650; text-align:left; }"
".nav:hover { background:#142137; color:#F5F8FC; }"
".nav:checked { background:#172A45; color:#9CC4FF; border:1px solid #294B75; }"
".topbar { background:#0B121D; border-bottom:1px solid #1D2A3B; }"
".eyebrow { color:#7186A2; font-size:9px; font-weight:800; letter-spacing:1.7px; }"
".heading { color:#F1F5FB; font-size:31px; font-weight:820; letter-spacing:-1px; }"
".subheading { color:#8799B1; font-size:12px; }"
".surface { background:#101A29; border:1px solid #25364D; border-radius:14px; }"
".surface-soft { background:#0D1725; border:1px solid #202F43; border-radius:12px; }"
".metric-label { color:#7F93AE; font-size:9px; font-weight:800; letter-spacing:1.25px; }"
".metric-value { color:#F1F6FD; font-size:26px; font-weight:820; letter-spacing:-.7px; }"
".metric-note { color:#71839B; font-size:10px; }"
".section-title { color:#E8EEF8; font-size:14px; font-weight:750; }"
".muted { color:#8395AD; font-size:11px; }"
".blue { color:#78AEFF; } .green { color:#73D8B7; } .amber { color:#F2BB70; }"
".primary { background:#3478F6; color:white; border:1px solid #5790FF; border-radius:8px; padding:9px 15px; font-weight:750; font-size:11px; }"
".primary:hover { background:#528CFF; }"
".secondary { background:#172438; color:#C2CEE0; border:1px solid #30445E; border-radius:8px; padding:8px 13px; font-weight:700; font-size:11px; }"
"entry, spinbutton, combobox { background:#0B1421; color:#EAF0F9; border:1px solid #2B3C52; border-radius:7px; padding:8px; }"
"treeview { background:#101A29; color:#DCE5F1; border:none; font-size:11px; }"
"treeview:selected { background:#234879; color:white; }"
"treeview header button { background:#172438; color:#91A5C0; border:0; border-bottom:1px solid #2B3D54; padding:9px 8px; font-size:9px; font-weight:800; }"
".tag { background:#17372F; color:#75D5B2; border:1px solid #285748; border-radius:20px; padding:5px 9px; font-size:9px; font-weight:800; }"
".tag-warn { background:#3A2C1A; color:#F0BD73; border:1px solid #604728; border-radius:20px; padding:5px 9px; font-size:9px; font-weight:800; }"
".footer { color:#52647D; font-size:9px; }"
".watermark { color:#8EA4C1; font-size:9px; font-weight:800; letter-spacing:1.15px; }"
".hero-value { color:#F4F7FC; font-size:34px; font-weight:850; letter-spacing:-1px; }"
".hero-label { color:#8FA2BB; font-size:10px; font-weight:800; letter-spacing:1.5px; }"
".hero-note { color:#7D91AB; font-size:11px; }"
".accent-line { background:#3478F6; border-radius:3px; min-width:3px; }"
"scrollbar slider { background:#344962; border-radius:8px; }"
"headerbar, headerbar.background { background-image:none; background-color:#080C13; color:#EAF0F8; border:0; border-bottom:1px solid #25364D; box-shadow:none; min-height:38px; }"
"headerbar .title { color:#EAF0F8; font-weight:800; font-size:12px; }"
"headerbar .subtitle { color:#7186A2; font-size:9px; }"
"headerbar button { background:#111D2D; background-image:none; color:#C7D4E5; border:1px solid #2B3D54; border-radius:7px; box-shadow:none; }"
"headerbar button:hover { background:#1A2C43; color:#FFFFFF; }"
"window decoration { background:#080C13; }";

static GtkWidget *lbl(const char *s,const char *cl){ GtkWidget *w=gtk_label_new(s); gtk_widget_set_halign(w,GTK_ALIGN_START); if(cl)gtk_style_context_add_class(gtk_widget_get_style_context(w),cl); return w; }
static GtkWidget *boxv(int gap,const char *cl){ GtkWidget *w=gtk_box_new(GTK_ORIENTATION_VERTICAL,gap); if(cl)gtk_style_context_add_class(gtk_widget_get_style_context(w),cl); return w; }
static GtkWidget *boxh(int gap){ return gtk_box_new(GTK_ORIENTATION_HORIZONTAL,gap); }
static GtkWidget *panel(int pad){ GtkWidget *w=boxv(10,"surface"); gtk_container_set_border_width(GTK_CONTAINER(w),pad); return w; }
static GtkWidget *btn(const char *s,const char *cl){ GtkWidget *b=gtk_button_new_with_label(s); gtk_style_context_add_class(gtk_widget_get_style_context(b),cl); return b; }
static int low_stock(const Product *p){ return p->current_stock+p->on_order < (int)ceil(p->daily_demand*p->lead_time+p->safety_stock); }
static void totals(double *value,int *units,int *alerts){ *value=0;*units=0;*alerts=0;for(int i=0;i<products.count;i++){Product*p=&products.products[i];*value+=p->price*p->current_stock;*units+=p->current_stock;if(low_stock(p))(*alerts)++;} }
static void refresh_inventory(void){ if(!inventory_model)return; gtk_list_store_clear(inventory_model); for(int i=0;i<products.count;i++){Product*p=&products.products[i];GtkTreeIter it;char id[24],price[32],stock[24],order[24],demand[32],lead[24];g_snprintf(id,sizeof id,"%d",p->product_id);g_snprintf(price,sizeof price,"₹ %.2f",p->price);g_snprintf(stock,sizeof stock,"%d",p->current_stock);g_snprintf(order,sizeof order,"%d",p->on_order);g_snprintf(demand,sizeof demand,"%.1f / day",p->daily_demand);g_snprintf(lead,sizeof lead,"%d days",p->lead_time);gtk_list_store_append(inventory_model,&it);gtk_list_store_set(inventory_model,&it,C_ID,id,C_NAME,p->name,C_PRICE,price,C_STOCK,stock,C_ORDER,order,C_DEMAND,demand,C_LEAD,lead,C_STATUS,low_stock(p)?"REVIEW":"HEALTHY",-1);} }
static void add_col(GtkTreeView *v,const char *title,int col,gboolean expand){GtkCellRenderer*r=gtk_cell_renderer_text_new();g_object_set(r,"ypad",11,"xpad",10,NULL);GtkTreeViewColumn*c=gtk_tree_view_column_new_with_attributes(title,r,"text",col,NULL);gtk_tree_view_column_set_resizable(c,TRUE);gtk_tree_view_column_set_expand(c,expand);gtk_tree_view_append_column(v,c);}
static gboolean draw_chart(GtkWidget*w,cairo_t*cr,gpointer d){(void)d;GtkAllocation a;gtk_widget_get_allocation(w,&a);double W=a.width,H=a.height,L=42,R=W-20,T=22,B=H-34; cairo_set_source_rgb(cr,.065,.095,.15);cairo_paint(cr);cairo_select_font_face(cr,"Inter",CAIRO_FONT_SLANT_NORMAL,CAIRO_FONT_WEIGHT_NORMAL);cairo_set_font_size(cr,9);for(int k=0;k<4;k++){double y=T+(B-T)*k/3.0;cairo_set_source_rgba(cr,.55,.65,.78,.13);cairo_move_to(cr,L,y);cairo_line_to(cr,R,y);cairo_stroke(cr);}double max=1;for(int i=0;i<products.count;i++)if(products.products[i].daily_demand>max)max=products.products[i].daily_demand;int n=products.count?products.count:1;double slot=(R-L)/n;for(int i=0;i<products.count;i++){double val=products.products[i].daily_demand,bh=(B-T-8)*val/max,x=L+i*slot+slot*.25,bw=slot*.5; cairo_pattern_t*p=cairo_pattern_create_linear(0,B-bh,0,B);cairo_pattern_add_color_stop_rgb(p,0,.42,.68,1);cairo_pattern_add_color_stop_rgb(p,1,.16,.39,.82);cairo_set_source(cr,p);cairo_rectangle(cr,x,B-bh,bw,bh);cairo_fill(cr);cairo_pattern_destroy(p);cairo_set_source_rgb(cr,.62,.71,.84);char name[14];g_strlcpy(name,products.products[i].name,sizeof name);cairo_text_extents_t e;cairo_text_extents(cr,name,&e);cairo_move_to(cr,x+(bw-e.width)/2,B+18);cairo_show_text(cr,name);}return FALSE;}
static GtkWidget *metric(const char*title,const char*value,const char*note,const char*accent){GtkWidget*w=boxv(7,"surface");gtk_container_set_border_width(GTK_CONTAINER(w),17);gtk_box_pack_start(GTK_BOX(w),lbl(title,"metric-label"),FALSE,FALSE,0);GtkWidget*v=lbl(value,"metric-value");if(accent)gtk_style_context_add_class(gtk_widget_get_style_context(v),accent);gtk_box_pack_start(GTK_BOX(w),v,FALSE,FALSE,0);gtk_box_pack_start(GTK_BOX(w),lbl(note,"metric-note"),FALSE,FALSE,0);return w;}
static void set_page(const char *name,const char *title,const char *subtitle){gtk_stack_set_visible_child_name(GTK_STACK(stack),name);gtk_label_set_text(GTK_LABEL(page_title),title);gtk_label_set_text(GTK_LABEL(page_subtitle),subtitle);char path[100];g_snprintf(path,sizeof path,"WORKSPACE     /     %s",name);for(char*p=path;*p;p++)if(*p>='a'&&*p<='z')*p=(char)(*p-'a'+'A');gtk_label_set_text(GTK_LABEL(crumb),path);}
static void nav_clicked(GtkButton*b,gpointer data){(void)b;const char*n=data;if(!strcmp(n,"overview"))set_page(n,"Business overview","A clear view of stock health, demand signals and inventory value.");else if(!strcmp(n,"inventory"))set_page(n,"Inventory","Manage products, stock positions and catalogue records.");else if(!strcmp(n,"forecast"))set_page(n,"Demand forecast","Estimate near-term demand using historical sales.");else if(!strcmp(n,"replenishment"))set_page(n,"Replenishment planner","Calculate purchase quantities from forecast demand and lead time.");else set_page(n,"Promotion optimiser","Compare Greedy selection with optimal 0/1 knapsack planning.");}
static void save_products(void){if(save_products_csv(PRODUCTS_FILE,&products)<0)gtk_widget_show(gtk_message_dialog_new(GTK_WINDOW(window),GTK_DIALOG_MODAL,GTK_MESSAGE_ERROR,GTK_BUTTONS_CLOSE,"Could not save %s",PRODUCTS_FILE));refresh_inventory();}
static GtkWidget *tree_from_model(void){GtkWidget*t=gtk_tree_view_new_with_model(GTK_TREE_MODEL(inventory_model));gtk_tree_view_set_headers_visible(GTK_TREE_VIEW(t),TRUE);gtk_tree_view_set_enable_search(GTK_TREE_VIEW(t),TRUE);gtk_tree_view_set_search_column(GTK_TREE_VIEW(t),C_NAME);add_col(GTK_TREE_VIEW(t),"SKU",C_ID,FALSE);add_col(GTK_TREE_VIEW(t),"PRODUCT",C_NAME,TRUE);add_col(GTK_TREE_VIEW(t),"UNIT PRICE",C_PRICE,FALSE);add_col(GTK_TREE_VIEW(t),"ON HAND",C_STOCK,FALSE);add_col(GTK_TREE_VIEW(t),"ON ORDER",C_ORDER,FALSE);add_col(GTK_TREE_VIEW(t),"DAILY DEMAND",C_DEMAND,FALSE);add_col(GTK_TREE_VIEW(t),"LEAD TIME",C_LEAD,FALSE);add_col(GTK_TREE_VIEW(t),"HEALTH",C_STATUS,FALSE);return t;}
static int selected_product(void){GtkTreeSelection*s=gtk_tree_view_get_selection(GTK_TREE_VIEW(inventory_tree));GtkTreeModel*m;GtkTreeIter it;if(!gtk_tree_selection_get_selected(s,&m,&it))return -1;char*id=NULL;gtk_tree_model_get(m,&it,C_ID,&id,-1);int result=id?atoi(id):-1;g_free(id);return search_product(&products,result);}
static void product_dialog(int index){Product p={0};if(index>=0)p=products.products[index];GtkWidget*d=gtk_dialog_new_with_buttons(index<0?"Add product":"Edit product",GTK_WINDOW(window),GTK_DIALOG_MODAL,"Cancel",GTK_RESPONSE_CANCEL,"Save product",GTK_RESPONSE_ACCEPT,NULL);gtk_window_set_default_size(GTK_WINDOW(d),420,-1);GtkWidget*area=gtk_dialog_get_content_area(GTK_DIALOG(d));GtkWidget*g=gtk_grid_new();gtk_grid_set_row_spacing(GTK_GRID(g),10);gtk_grid_set_column_spacing(GTK_GRID(g),12);gtk_container_set_border_width(GTK_CONTAINER(g),18);gtk_container_add(GTK_CONTAINER(area),g);const char*names[]={"Product ID","Product name","Unit price (₹)","Current stock","On order","Daily demand","Lead time (days)","Safety stock"};GtkWidget*inputs[8];for(int i=0;i<8;i++){GtkWidget*l=lbl(names[i],"muted");gtk_grid_attach(GTK_GRID(g),l,0,i,1,1);if(i==1){inputs[i]=gtk_entry_new();gtk_entry_set_max_length(GTK_ENTRY(inputs[i]),MAX_NAME_LENGTH-1);}else if(i==0||i==3||i==4||i==6||i==7){inputs[i]=gtk_spin_button_new_with_range(i==0?1:0,1000000,1);}else inputs[i]=gtk_spin_button_new_with_range(0,1000000,.1);gtk_widget_set_hexpand(inputs[i],TRUE);gtk_grid_attach(GTK_GRID(g),inputs[i],1,i,1,1);}gtk_spin_button_set_value(GTK_SPIN_BUTTON(inputs[0]),p.product_id);gtk_entry_set_text(GTK_ENTRY(inputs[1]),p.name);gtk_spin_button_set_value(GTK_SPIN_BUTTON(inputs[2]),p.price);gtk_spin_button_set_value(GTK_SPIN_BUTTON(inputs[3]),p.current_stock);gtk_spin_button_set_value(GTK_SPIN_BUTTON(inputs[4]),p.on_order);gtk_spin_button_set_value(GTK_SPIN_BUTTON(inputs[5]),p.daily_demand);gtk_spin_button_set_value(GTK_SPIN_BUTTON(inputs[6]),p.lead_time);gtk_spin_button_set_value(GTK_SPIN_BUTTON(inputs[7]),p.safety_stock);if(index>=0)gtk_widget_set_sensitive(inputs[0],FALSE);gtk_widget_show_all(d);if(gtk_dialog_run(GTK_DIALOG(d))==GTK_RESPONSE_ACCEPT){Product q={0};q.product_id=(int)gtk_spin_button_get_value(GTK_SPIN_BUTTON(inputs[0]));g_strlcpy(q.name,gtk_entry_get_text(GTK_ENTRY(inputs[1])),sizeof q.name);q.price=gtk_spin_button_get_value(GTK_SPIN_BUTTON(inputs[2]));q.current_stock=(int)gtk_spin_button_get_value(GTK_SPIN_BUTTON(inputs[3]));q.on_order=(int)gtk_spin_button_get_value(GTK_SPIN_BUTTON(inputs[4]));q.daily_demand=gtk_spin_button_get_value(GTK_SPIN_BUTTON(inputs[5]));q.lead_time=(int)gtk_spin_button_get_value(GTK_SPIN_BUTTON(inputs[6]));q.safety_stock=(int)gtk_spin_button_get_value(GTK_SPIN_BUTTON(inputs[7]));if(!q.name[0]||q.price<=0||q.daily_demand<0){GtkWidget*m=gtk_message_dialog_new(GTK_WINDOW(window),GTK_DIALOG_MODAL,GTK_MESSAGE_WARNING,GTK_BUTTONS_CLOSE,"Enter a name, positive price and valid demand.");gtk_dialog_run(GTK_DIALOG(m));gtk_widget_destroy(m);}else if(index<0?add_product(&products,q)<0:update_product(&products,q)<0){GtkWidget*m=gtk_message_dialog_new(GTK_WINDOW(window),GTK_DIALOG_MODAL,GTK_MESSAGE_ERROR,GTK_BUTTONS_CLOSE,"Could not save product. Check the product ID and catalogue limit.");gtk_dialog_run(GTK_DIALOG(m));gtk_widget_destroy(m);}else save_products();}gtk_widget_destroy(d);}
static void add_clicked(GtkButton*b,gpointer d){(void)b;(void)d;product_dialog(-1);}static void edit_clicked(GtkButton*b,gpointer d){(void)b;(void)d;int i=selected_product();if(i<0){GtkWidget*m=gtk_message_dialog_new(GTK_WINDOW(window),GTK_DIALOG_MODAL,GTK_MESSAGE_INFO,GTK_BUTTONS_CLOSE,"Select a product first.");gtk_dialog_run(GTK_DIALOG(m));gtk_widget_destroy(m);return;}product_dialog(i);}static void delete_clicked(GtkButton*b,gpointer d){(void)b;(void)d;int i=selected_product();if(i<0)return;GtkWidget*m=gtk_message_dialog_new(GTK_WINDOW(window),GTK_DIALOG_MODAL,GTK_MESSAGE_WARNING,GTK_BUTTONS_YES_NO,"Delete %s from inventory?",products.products[i].name);int r=gtk_dialog_run(GTK_DIALOG(m));gtk_widget_destroy(m);if(r==GTK_RESPONSE_YES&&remove_product(&products,products.products[i].product_id)==0)save_products();}
static void search_changed(GtkEditable*e,gpointer d){(void)d;const char*q=gtk_entry_get_text(GTK_ENTRY(e));GtkTreeModel*m=GTK_TREE_MODEL(inventory_model);GtkTreeIter it;gboolean valid=gtk_tree_model_get_iter_first(m,&it);while(valid){char*name=NULL,*id=NULL;gtk_tree_model_get(m,&it,C_NAME,&name,C_ID,&id,-1);gboolean match=!q[0]||(name&&g_ascii_strdown(name,-1)&&strstr(g_ascii_strdown(name,-1),g_ascii_strdown(q,-1)))||(id&&strstr(id,q));GtkTreePath*p=gtk_tree_model_get_path(m,&it);if(match)gtk_tree_view_set_cursor(GTK_TREE_VIEW(inventory_tree),p,NULL,FALSE);gtk_tree_path_free(p);g_free(name);g_free(id);valid=gtk_tree_model_iter_next(m,&it);} }
static void refresh_clicked(GtkButton*b,gpointer d){(void)b;(void)d;load_products_csv(PRODUCTS_FILE,&products);load_sales_csv(SALES_FILE,&sales,&products);refresh_inventory();gtk_widget_queue_draw(window);}
static GtkWidget *build_overview(void){
    GtkWidget *root=boxv(15,NULL);
    double value; int units,alerts; totals(&value,&units,&alerts);
    char sku[24],unit[32],money[48],alert[24];
    g_snprintf(sku,sizeof sku,"%02d",products.count);
    g_snprintf(unit,sizeof unit,"%d",units);
    g_snprintf(money,sizeof money,"₹ %.0f",value);
    g_snprintf(alert,sizeof alert,"%02d",alerts);

    /* Editorial hero: one dominant business metric, not four equal cards. */
    GtkWidget *hero=boxh(0), *hero_left=boxv(9,NULL), *hero_right=boxv(8,NULL);
    gtk_style_context_add_class(gtk_widget_get_style_context(hero),"surface");
    gtk_container_set_border_width(GTK_CONTAINER(hero),20);
    gtk_box_pack_start(GTK_BOX(hero_left),lbl("INVENTORY AT A GLANCE","hero-label"),FALSE,FALSE,0);
    gtk_box_pack_start(GTK_BOX(hero_left),lbl(money,"hero-value"),FALSE,FALSE,0);
    gtk_box_pack_start(GTK_BOX(hero_left),lbl("Current retail value of stock on hand","hero-note"),FALSE,FALSE,0);
    GtkWidget *hero_rule=gtk_box_new(GTK_ORIENTATION_HORIZONTAL,0);
    gtk_widget_set_size_request(hero_rule,42,3);
    gtk_style_context_add_class(gtk_widget_get_style_context(hero_rule),"accent-line");
    gtk_box_pack_start(GTK_BOX(hero_left),hero_rule,FALSE,FALSE,3);
    gtk_box_pack_start(GTK_BOX(hero),hero_left,TRUE,TRUE,0);
    GtkWidget *mini=boxh(0);
    const char *ml[]={"ACTIVE SKUS","UNITS ON HAND","STOCK ALERTS"};
    const char *mv[]={sku,unit,alert};
    const char *mn[]={"Catalogue records","Available units",alerts?"Needs review":"All clear"};
    for(int i=0;i<3;i++){
        GtkWidget *cell=boxv(6,NULL);
        gtk_container_set_border_width(GTK_CONTAINER(cell),12);
        gtk_box_pack_start(GTK_BOX(cell),lbl(ml[i],"metric-label"),FALSE,FALSE,0);
        GtkWidget *v=lbl(mv[i],"metric-value");
        if(i==2)gtk_style_context_add_class(gtk_widget_get_style_context(v),alerts?"amber":"green");
        gtk_box_pack_start(GTK_BOX(cell),v,FALSE,FALSE,0);
        gtk_box_pack_start(GTK_BOX(cell),lbl(mn[i],"metric-note"),FALSE,FALSE,0);
        if(i)gtk_box_pack_start(GTK_BOX(mini),gtk_separator_new(GTK_ORIENTATION_VERTICAL),FALSE,FALSE,0);
        gtk_box_pack_start(GTK_BOX(mini),cell,TRUE,TRUE,0);
    }
    gtk_box_pack_start(GTK_BOX(hero_right),mini,TRUE,TRUE,0);
    gtk_widget_set_size_request(hero_right,520,-1);
    gtk_box_pack_start(GTK_BOX(hero),hero_right,FALSE,FALSE,0);
    gtk_box_pack_start(GTK_BOX(root),hero,FALSE,FALSE,0);

    /* Main analytics canvas and a deliberately narrow action rail. */
    GtkWidget *analytics=boxh(13), *chart=panel(16), *rail=boxv(12,NULL);
    GtkWidget *chart_head=boxh(8), *chart_titles=boxv(4,NULL);
    gtk_box_pack_start(GTK_BOX(chart_titles),lbl("Demand signals","section-title"),FALSE,FALSE,0);
    gtk_box_pack_start(GTK_BOX(chart_titles),lbl("Average daily demand across the catalogue","muted"),FALSE,FALSE,0);
    gtk_box_pack_start(GTK_BOX(chart_head),chart_titles,TRUE,TRUE,0);
    gtk_box_pack_end(GTK_BOX(chart_head),lbl("UNITS / DAY","eyebrow"),FALSE,FALSE,0);
    gtk_box_pack_start(GTK_BOX(chart),chart_head,FALSE,FALSE,2);
    GtkWidget *area=gtk_drawing_area_new();
    gtk_widget_set_size_request(area,-1,205);
    g_signal_connect(area,"draw",G_CALLBACK(draw_chart),NULL);
    gtk_box_pack_start(GTK_BOX(chart),area,TRUE,TRUE,0);
    gtk_box_pack_start(GTK_BOX(analytics),chart,TRUE,TRUE,0);

    GtkWidget *health=panel(16);
    gtk_widget_set_size_request(health,250,-1);
    GtkWidget *health_head=boxh(6);
    gtk_box_pack_start(GTK_BOX(health_head),lbl("Stock watch","section-title"),TRUE,TRUE,0);
    gtk_box_pack_end(GTK_BOX(health_head),lbl(alerts?"ACTION":"CLEAR",alerts?"tag-warn":"tag"),FALSE,FALSE,0);
    gtk_box_pack_start(GTK_BOX(health),health_head,FALSE,FALSE,0);
    gtk_box_pack_start(GTK_BOX(health),lbl("Items below lead-time requirement","muted"),FALSE,FALSE,0);
    gtk_box_pack_start(GTK_BOX(health),gtk_separator_new(GTK_ORIENTATION_HORIZONTAL),FALSE,FALSE,2);
    int shown=0;
    for(int i=0;i<products.count;i++) if(low_stock(&products.products[i])){
        Product *p=&products.products[i]; GtkWidget *item=boxv(4,NULL);
        GtkWidget *nm=lbl(p->name,"section-title");
        char t[96]; g_snprintf(t,sizeof t,"%d on hand   ·   %.1f/day",p->current_stock,p->daily_demand);
        gtk_box_pack_start(GTK_BOX(item),nm,FALSE,FALSE,0);
        gtk_box_pack_start(GTK_BOX(item),lbl(t,"muted"),FALSE,FALSE,0);
        gtk_box_pack_start(GTK_BOX(health),item,FALSE,FALSE,7); shown++;
    }
    if(!shown)gtk_box_pack_start(GTK_BOX(health),lbl("No products need immediate attention.","green"),FALSE,FALSE,5);
    gtk_box_pack_start(GTK_BOX(health),rail,FALSE,FALSE,0);
    gtk_box_pack_start(GTK_BOX(analytics),health,FALSE,FALSE,0);
    gtk_box_pack_start(GTK_BOX(root),analytics,FALSE,FALSE,0);

    /* Full-width compact catalogue table; scrolls only when the window is short. */
    GtkWidget *catalogue=panel(0), *cathead=boxh(8), *cattext=boxv(3,NULL);
    gtk_container_set_border_width(GTK_CONTAINER(cathead),14);
    gtk_box_pack_start(GTK_BOX(cattext),lbl("Catalogue","section-title"),FALSE,FALSE,0);
    gtk_box_pack_start(GTK_BOX(cattext),lbl("Stock positions and replenishment health","muted"),FALSE,FALSE,0);
    gtk_box_pack_start(GTK_BOX(cathead),cattext,TRUE,TRUE,0);
    char count[40];g_snprintf(count,sizeof count,"%d PRODUCTS",products.count);
    gtk_box_pack_end(GTK_BOX(cathead),lbl(count,"eyebrow"),FALSE,FALSE,0);
    gtk_box_pack_start(GTK_BOX(catalogue),cathead,FALSE,FALSE,0);
    GtkWidget *scroll=gtk_scrolled_window_new(NULL,NULL);
    gtk_scrolled_window_set_policy(GTK_SCROLLED_WINDOW(scroll),GTK_POLICY_AUTOMATIC,GTK_POLICY_AUTOMATIC);
    gtk_widget_set_size_request(scroll,-1,160);
    GtkWidget *snapshot=tree_from_model();
    gtk_container_add(GTK_CONTAINER(scroll),snapshot);
    gtk_box_pack_start(GTK_BOX(catalogue),scroll,TRUE,TRUE,0);
    gtk_box_pack_start(GTK_BOX(root),catalogue,TRUE,TRUE,0);
    return root;
}
static GtkWidget *build_inventory(void){GtkWidget*r=boxv(14,NULL);GtkWidget*toolbar=boxh(8);search_entry=gtk_search_entry_new();gtk_entry_set_placeholder_text(GTK_ENTRY(search_entry),"Search by product name or SKU...");gtk_widget_set_size_request(search_entry,260,-1);g_signal_connect(search_entry,"changed",G_CALLBACK(search_changed),NULL);gtk_box_pack_start(GTK_BOX(toolbar),search_entry,TRUE,TRUE,0);GtkWidget*add=btn("＋  Add product","primary"),*edit=btn("Edit","secondary"),*del=btn("Delete","secondary");g_signal_connect(add,"clicked",G_CALLBACK(add_clicked),NULL);g_signal_connect(edit,"clicked",G_CALLBACK(edit_clicked),NULL);g_signal_connect(del,"clicked",G_CALLBACK(delete_clicked),NULL);gtk_box_pack_end(GTK_BOX(toolbar),del,FALSE,FALSE,0);gtk_box_pack_end(GTK_BOX(toolbar),edit,FALSE,FALSE,0);gtk_box_pack_end(GTK_BOX(toolbar),add,FALSE,FALSE,0);gtk_box_pack_start(GTK_BOX(r),toolbar,FALSE,FALSE,0);GtkWidget*p=panel(0);GtkWidget*s=gtk_scrolled_window_new(NULL,NULL);gtk_container_add(GTK_CONTAINER(s),inventory_tree);gtk_box_pack_start(GTK_BOX(p),s,TRUE,TRUE,0);gtk_box_pack_start(GTK_BOX(r),p,TRUE,TRUE,0);return r;}
static GtkWidget *product_combo(void){GtkWidget*c=gtk_combo_box_text_new();for(int i=0;i<products.count;i++){char t[140];g_snprintf(t,sizeof t,"%d — %s",products.products[i].product_id,products.products[i].name);gtk_combo_box_text_append_text(GTK_COMBO_BOX_TEXT(c),t);}if(products.count)gtk_combo_box_set_active(GTK_COMBO_BOX(c),0);return c;}
static int combo_index(GtkComboBox*c){int i=gtk_combo_box_get_active(c);return i>=0&&i<products.count?i:-1;}
static void forecast_run(GtkButton*b,gpointer data){(void)b;GtkWidget**w=data;int i=combo_index(GTK_COMBO_BOX(w[0]));int days=gtk_spin_button_get_value_as_int(GTK_SPIN_BUTTON(w[1]));if(i<0)return;Product*p=&products.products[i];SalesHistory*h=find_sales_history(&sales,p->product_id);double f=h?moving_average_forecast(h,days):p->daily_demand;char out[180];g_snprintf(out,sizeof out,"Forecast for %s: %.2f units/day\nForecast horizon: %d days\nEstimated demand over horizon: %.2f units",p->name,f,days,f*days);gtk_label_set_text(GTK_LABEL(w[2]),out);}
static GtkWidget *build_forecast(void){GtkWidget*r=boxv(16,NULL),*p=panel(20);gtk_box_pack_start(GTK_BOX(p),lbl("Moving average forecast","section-title"),FALSE,FALSE,0);gtk_box_pack_start(GTK_BOX(p),lbl("Select a SKU and averaging window. If no sales history is available, the catalogue demand rate is used.","muted"),FALSE,FALSE,0);GtkWidget*g=gtk_grid_new();gtk_grid_set_row_spacing(GTK_GRID(g),12);gtk_grid_set_column_spacing(GTK_GRID(g),12);gtk_container_set_border_width(GTK_CONTAINER(g),5);GtkWidget*c=product_combo(),*days=gtk_spin_button_new_with_range(1,MAX_SALES_DAYS,1);gtk_spin_button_set_value(GTK_SPIN_BUTTON(days),7);gtk_grid_attach(GTK_GRID(g),lbl("PRODUCT","eyebrow"),0,0,1,1);gtk_grid_attach(GTK_GRID(g),lbl("AVERAGING WINDOW (DAYS)","eyebrow"),1,0,1,1);gtk_grid_attach(GTK_GRID(g),c,0,1,1,1);gtk_grid_attach(GTK_GRID(g),days,1,1,1,1);GtkWidget*out=lbl("Choose a product and run the forecast.","blue");GtkWidget*run=btn("Calculate forecast","primary");GtkWidget*arr[]={c,days,out};g_signal_connect(run,"clicked",G_CALLBACK(forecast_run),arr);gtk_grid_attach(GTK_GRID(g),run,2,1,1,1);gtk_box_pack_start(GTK_BOX(p),g,FALSE,FALSE,0);gtk_box_pack_start(GTK_BOX(p),gtk_separator_new(GTK_ORIENTATION_HORIZONTAL),FALSE,FALSE,4);gtk_box_pack_start(GTK_BOX(p),out,FALSE,FALSE,5);gtk_box_pack_start(GTK_BOX(r),p,FALSE,FALSE,0);return r;}
static void replenishment_run(GtkButton*b,gpointer data){(void)b;GtkWidget**w=data;int i=combo_index(GTK_COMBO_BOX(w[0]));if(i<0)return;Product*p=&products.products[i];SalesHistory*h=find_sales_history(&sales,p->product_id);double f=h?moving_average_forecast(h,7):p->daily_demand;int q=calculate_replenishment(p,f);char out[200];g_snprintf(out,sizeof out,"%s\nForecast demand: %.2f units/day\nLead-time demand + safety stock: %.0f units\nRecommended order quantity: %d units",p->name,f,ceil(f*p->lead_time+p->safety_stock),q);gtk_label_set_text(GTK_LABEL(w[1]),out);}
static GtkWidget *build_replenishment(void){GtkWidget*r=boxv(16,NULL),*p=panel(20);gtk_box_pack_start(GTK_BOX(p),lbl("Purchase recommendation","section-title"),FALSE,FALSE,0);gtk_box_pack_start(GTK_BOX(p),lbl("Uses forecast demand, lead time, safety stock, current stock and units already on order.","muted"),FALSE,FALSE,0);GtkWidget*row=boxh(12),*c=product_combo(),*out=lbl("Select a product to calculate its replenishment quantity.","blue"),*run=btn("Calculate quantity","primary");GtkWidget*arr[]={c,out};g_signal_connect(run,"clicked",G_CALLBACK(replenishment_run),arr);gtk_box_pack_start(GTK_BOX(row),c,TRUE,TRUE,0);gtk_box_pack_start(GTK_BOX(row),run,FALSE,FALSE,0);gtk_box_pack_start(GTK_BOX(p),row,FALSE,FALSE,0);gtk_box_pack_start(GTK_BOX(p),gtk_separator_new(GTK_ORIENTATION_HORIZONTAL),FALSE,FALSE,5);gtk_box_pack_start(GTK_BOX(p),out,FALSE,FALSE,5);gtk_box_pack_start(GTK_BOX(r),p,FALSE,FALSE,0);return r;}
static void promotion_run(GtkButton*b,gpointer data){(void)b;GtkWidget**w=data;int budget=gtk_spin_button_get_value_as_int(GTK_SPIN_BUTTON(w[0]));PromotionCollection c;initialize_promotions(&c);Promotion samples[]={{1,"Weekend bundle",180,420},{2,"Loyalty offer",250,560},{3,"Seasonal discount",120,260},{4,"Multi-buy campaign",300,700},{5,"Clearance promotion",90,180}};for(int i=0;i<5;i++)add_promotion(&c,samples[i]);int gi[MAX_PROMOTIONS],di[MAX_PROMOTIONS],gc=0,dc=0,gp=0,dp=0;greedy_select_promotions(&c,budget,gi,&gc,&gp);dp_select_promotions(&c,budget,di,&dc,&dp);char out[220];g_snprintf(out,sizeof out,"Budget: ₹%d\nGreedy — spend ₹%d · expected profit ₹%d\nDynamic programming — spend ₹%d · expected profit ₹%d\nDP advantage: ₹%d",budget,gc,gp,dc,dp,dp-gp);gtk_label_set_text(GTK_LABEL(w[1]),out);}
static GtkWidget *build_promotions(void){GtkWidget*r=boxv(16,NULL),*p=panel(20);gtk_box_pack_start(GTK_BOX(p),lbl("Promotion budget optimiser","section-title"),FALSE,FALSE,0);gtk_box_pack_start(GTK_BOX(p),lbl("Compare a greedy profit-to-cost heuristic against the optimal 0/1 knapsack solution.","muted"),FALSE,FALSE,0);GtkWidget*row=boxh(10),*budget=gtk_spin_button_new_with_range(0,1000000,50),*run=btn("Optimise budget","primary"),*out=lbl("Enter a campaign budget to compare the algorithms.","blue");gtk_spin_button_set_value(GTK_SPIN_BUTTON(budget),500);GtkWidget*arr[]={budget,out};g_signal_connect(run,"clicked",G_CALLBACK(promotion_run),arr);gtk_box_pack_start(GTK_BOX(row),lbl("BUDGET (₹)","eyebrow"),FALSE,FALSE,0);gtk_box_pack_start(GTK_BOX(row),budget,FALSE,FALSE,0);gtk_box_pack_start(GTK_BOX(row),run,FALSE,FALSE,0);gtk_box_pack_start(GTK_BOX(p),row,FALSE,FALSE,0);gtk_box_pack_start(GTK_BOX(p),gtk_separator_new(GTK_ORIENTATION_HORIZONTAL),FALSE,FALSE,5);gtk_box_pack_start(GTK_BOX(p),out,FALSE,FALSE,5);gtk_box_pack_start(GTK_BOX(r),p,FALSE,FALSE,0);GtkWidget*n=panel(18);gtk_box_pack_start(GTK_BOX(n),lbl("Evaluation note","section-title"),FALSE,FALSE,0);gtk_box_pack_start(GTK_BOX(n),lbl("The promotion set is currently a demonstration dataset embedded in the GUI. Replace it with a promotion CSV before treating these results as live business recommendations.","muted"),FALSE,FALSE,0);gtk_box_pack_start(GTK_BOX(r),n,FALSE,FALSE,0);return r;}
static void activate(GtkApplication*app,gpointer data){(void)data;initialize_collection(&products);if(load_products_csv(PRODUCTS_FILE,&products)<0)products.count=0;sales.count=0;load_sales_csv(SALES_FILE,&sales,&products);GtkCssProvider*provider=gtk_css_provider_new();gtk_css_provider_load_from_data(provider,css,-1,NULL);gtk_style_context_add_provider_for_screen(gdk_screen_get_default(),GTK_STYLE_PROVIDER(provider),GTK_STYLE_PROVIDER_PRIORITY_APPLICATION);window=gtk_application_window_new(app);gtk_window_set_title(GTK_WINDOW(window),"DemandIQ — Retail Intelligence");gtk_window_set_default_size(GTK_WINDOW(window),1500,960);gtk_window_set_position(GTK_WINDOW(window),GTK_WIN_POS_CENTER);
GtkWidget *hb=gtk_header_bar_new();
    gtk_header_bar_set_title(GTK_HEADER_BAR(hb),"DemandIQ");
    gtk_header_bar_set_subtitle(GTK_HEADER_BAR(hb),"RETAIL INTELLIGENCE");
    gtk_header_bar_set_show_close_button(GTK_HEADER_BAR(hb),TRUE);
    gtk_window_set_titlebar(GTK_WINDOW(window),hb);
    GtkWidget*shell=boxh(0);gtk_container_add(GTK_CONTAINER(window),shell);GtkWidget*side=boxv(0,"sidebar");gtk_widget_set_size_request(side,224,-1);gtk_container_set_border_width(GTK_CONTAINER(side),18);GtkWidget*brand=boxh(9);gtk_box_pack_start(GTK_BOX(brand),lbl("D","brandmark"),FALSE,FALSE,0);gtk_box_pack_start(GTK_BOX(brand),lbl("DemandIQ","brand"),FALSE,FALSE,0);gtk_box_pack_start(GTK_BOX(side),brand,FALSE,FALSE,4);gtk_box_pack_start(GTK_BOX(side),lbl("RETAIL INTELLIGENCE","micro"),FALSE,FALSE,25);gtk_box_pack_start(GTK_BOX(side),lbl("WORKSPACE","micro"),FALSE,FALSE,20);const char*names[]={"◈   Overview","▦   Inventory","⌁   Demand forecast","↗   Replenishment","◇   Promotions"};const char*ids[]={"overview","inventory","forecast","replenishment","promotions"};for(int i=0;i<5;i++){GtkWidget*b=gtk_toggle_button_new_with_label(names[i]);gtk_style_context_add_class(gtk_widget_get_style_context(b),"nav");gtk_widget_set_halign(b,GTK_ALIGN_FILL);g_signal_connect(b,"clicked",G_CALLBACK(nav_clicked),(gpointer)ids[i]);gtk_box_pack_start(GTK_BOX(side),b,FALSE,FALSE,3);if(i==0)gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(b),TRUE);}GtkWidget*sp=gtk_box_new(GTK_ORIENTATION_VERTICAL,0);gtk_box_pack_start(GTK_BOX(side),sp,TRUE,TRUE,0);gtk_box_pack_start(GTK_BOX(side),gtk_separator_new(GTK_ORIENTATION_HORIZONTAL),FALSE,FALSE,12);gtk_box_pack_start(GTK_BOX(side),lbl("DEMANDIQ  ·  C17 EDITION","footer"),FALSE,FALSE,2);gtk_box_pack_start(GTK_BOX(shell),side,FALSE,FALSE,0);GtkWidget*body=boxv(0,NULL);gtk_box_pack_start(GTK_BOX(shell),body,TRUE,TRUE,0);GtkWidget*top=boxh(10);gtk_container_set_border_width(GTK_CONTAINER(top),16);gtk_style_context_add_class(gtk_widget_get_style_context(top),"topbar");crumb=lbl("WORKSPACE     /     OVERVIEW","eyebrow");gtk_box_pack_start(GTK_BOX(top),crumb,TRUE,TRUE,0);gtk_box_pack_end(GTK_BOX(top),lbl("●  LOCAL DATA","tag"),FALSE,FALSE,0);gtk_box_pack_start(GTK_BOX(body),top,FALSE,FALSE,0);GtkWidget*content=boxv(14,NULL);gtk_container_set_border_width(GTK_CONTAINER(content),27);gtk_box_pack_start(GTK_BOX(body),content,TRUE,TRUE,0);GtkWidget*title=boxv(5,NULL);page_title=lbl("Business overview","heading");page_subtitle=lbl("A clear view of stock health, demand signals and inventory value.","subheading");gtk_box_pack_start(GTK_BOX(title),lbl("YOUR RETAIL WORKSPACE","eyebrow"),FALSE,FALSE,0);gtk_box_pack_start(GTK_BOX(title),page_title,FALSE,FALSE,0);gtk_box_pack_start(GTK_BOX(title),page_subtitle,FALSE,FALSE,0);GtkWidget*titlebar=boxh(10);gtk_box_pack_start(GTK_BOX(titlebar),title,TRUE,TRUE,0);GtkWidget*refresh=btn("↻  Refresh","secondary");g_signal_connect(refresh,"clicked",G_CALLBACK(refresh_clicked),NULL);gtk_box_pack_end(GTK_BOX(titlebar),refresh,FALSE,FALSE,0);gtk_box_pack_start(GTK_BOX(content),titlebar,FALSE,FALSE,4);stack=gtk_stack_new();gtk_stack_set_transition_type(GTK_STACK(stack),GTK_STACK_TRANSITION_TYPE_CROSSFADE);gtk_stack_set_transition_duration(GTK_STACK(stack),140);gtk_widget_set_vexpand(stack,TRUE);inventory_model=gtk_list_store_new(C_COUNT,G_TYPE_STRING,G_TYPE_STRING,G_TYPE_STRING,G_TYPE_STRING,G_TYPE_STRING,G_TYPE_STRING,G_TYPE_STRING,G_TYPE_STRING);refresh_inventory();inventory_tree=tree_from_model();gtk_stack_add_named(GTK_STACK(stack),build_overview(),"overview");gtk_stack_add_named(GTK_STACK(stack),build_inventory(),"inventory");gtk_stack_add_named(GTK_STACK(stack),build_forecast(),"forecast");gtk_stack_add_named(GTK_STACK(stack),build_replenishment(),"replenishment");gtk_stack_add_named(GTK_STACK(stack),build_promotions(),"promotions");gtk_box_pack_start(GTK_BOX(content),stack,TRUE,TRUE,0);
    /* Fixed application footer: stays visible while page content scrolls. */
    GtkWidget *footer=gtk_box_new(GTK_ORIENTATION_HORIZONTAL,0);
    gtk_style_context_add_class(gtk_widget_get_style_context(footer),"topbar");
    gtk_container_set_border_width(GTK_CONTAINER(footer),8);
    GtkWidget *footer_left=lbl("DEMANDIQ  /  RETAIL INTELLIGENCE","footer");
    gtk_box_pack_start(GTK_BOX(footer),footer_left,FALSE,FALSE,0);
    GtkWidget *signature=lbl("SANCHIT ARORA   ·   SAP ID 590023525","watermark");
    gtk_widget_set_halign(signature,GTK_ALIGN_END);
    gtk_box_pack_end(GTK_BOX(footer),signature,FALSE,FALSE,0);
    gtk_box_pack_start(GTK_BOX(body),footer,FALSE,FALSE,0);
    gtk_widget_show_all(window);g_object_unref(provider);}
int main(int argc,char**argv){GtkApplication*app=gtk_application_new("com.demandiq.desktop",G_APPLICATION_DEFAULT_FLAGS);g_signal_connect(app,"activate",G_CALLBACK(activate),NULL);int status=g_application_run(G_APPLICATION(app),argc,argv);g_object_unref(app);return status;}
