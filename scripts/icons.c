// Run from the repository root with libcairo.
#include <cairo.h>
#include <math.h>
#include <stdio.h>
static cairo_t *c;
static void line(double x,double y,double u,double v) {
    cairo_move_to(c,x,y); cairo_line_to(c,u,v); cairo_stroke(c);
}
static void ring(double x,double y,double r) {
    cairo_arc(c,x,y,r,0,2*M_PI); cairo_stroke(c);
}
int main(void) {
    const char *names[]={"menu","search","person","refresh","home","history","star","feed","recent","hot","more","close","play","pause","back","next","expand","info","download","qr","logout","grid2","grid3","fold","return","start-round","pause-round","cancel-round","rewind10","forward10","comments","danmu","danmu-on"};
    for(int i=0;i<33;i++){
        if ((i >= 12 && i <= 15) || i == 23) continue;
        cairo_surface_t *s=cairo_image_surface_create(CAIRO_FORMAT_ARGB32,i>=25?192:96,i>=25?192:96);
        c=cairo_create(s); cairo_set_source_rgb(c,1,1,1);
        cairo_set_line_width(c,6); cairo_set_line_cap(c,CAIRO_LINE_CAP_ROUND); cairo_set_line_join(c,CAIRO_LINE_JOIN_ROUND);
        if(i>=25)cairo_scale(c,2,2);
        switch(i){
        case 30:
            cairo_move_to(c,12,16);cairo_line_to(c,84,16);cairo_line_to(c,84,68);
            cairo_line_to(c,46,68);cairo_line_to(c,26,83);cairo_line_to(c,26,68);cairo_line_to(c,12,68);
            cairo_close_path(c);cairo_stroke(c);
            for(int x=30;x<=66;x+=18){cairo_arc(c,x,43,4,0,2*M_PI);cairo_fill(c);}break;
        case 31: case 32:
            if(i==32)cairo_set_source_rgb(c,1,.55,.68);
            cairo_rectangle(c,10,18,76,60);cairo_stroke(c);
            line(24,36,48,36);line(61,36,72,36);line(40,58,72,58);line(24,58,27,58);break;
        case 25: case 26: case 27:
            cairo_set_source_rgb(c,1,.55,.68);cairo_arc(c,48,48,47,0,2*M_PI);cairo_fill(c);
            cairo_set_source_rgb(c,.105,.063,.09);
            if(i==25){cairo_move_to(c,37,27);cairo_line_to(c,69,48);cairo_line_to(c,37,69);cairo_close_path(c);cairo_fill(c);}
            if(i==26){cairo_set_line_width(c,9);line(39,31,39,65);line(57,31,57,65);}
            if(i==27){line(33,33,63,63);line(33,63,63,33);}
            break;
        case 28: case 29:
            cairo_set_line_width(c,5);
            cairo_save(c);
            if(i==29){cairo_translate(c,96,0);cairo_scale(c,-1,1);}
            cairo_arc(c,48,52,34,-M_PI/2,M_PI*1.27);cairo_stroke(c);
            line(47,18,59,7);line(47,18,59,29);
            cairo_restore(c);
            line(30,45,37,40);line(37,40,37,64);
            cairo_save(c);cairo_translate(c,57,52);cairo_scale(c,.72,1);ring(0,0,12);cairo_restore(c);
            break;
        case 0: for(int y=26;y<80;y+=22)line(15,y,y==70?61:81,y); break;
        case 1: ring(41,41,25);line(60,60,81,81);break;
        case 2: ring(48,32,16);cairo_arc(c,48,83,28,M_PI,2*M_PI);cairo_stroke(c);break;
        case 3: cairo_arc(c,48,48,30,-.5,4.9);cairo_stroke(c);line(55,18,40,9);line(55,18,41,32);break;
        case 4: line(12,44,48,14);line(48,14,84,44);line(22,40,22,78);line(22,78,74,78);line(74,78,74,40);line(48,78,48,60);break;
        case 5: ring(48,48,32);line(48,26,48,48);line(48,48,63,58);break;
        case 6: for(int j=0;j<10;j++){double a=j*M_PI/5-M_PI/2,r=j%2?18:36;cairo_line_to(c,48+r*cos(a),49+r*sin(a));}cairo_close_path(c);cairo_stroke(c);break;
        case 7: for(int r=26;r<80;r+=26){cairo_arc(c,21,75,r,-M_PI/2,0);cairo_stroke(c);}ring(21,75,4);break;
        case 8: cairo_rectangle(c,13,22,70,49);cairo_stroke(c);line(34,82,62,82);break;
        case 9: cairo_move_to(c,48,83);cairo_curve_to(c,5,76,20,44,34,30);cairo_line_to(c,36,49);cairo_curve_to(c,51,37,52,21,49,10);cairo_curve_to(c,89,43,84,76,48,83);cairo_stroke(c);break;
        case 10: line(16,48,80,48);line(48,16,48,80);break;
        case 11: line(24,24,72,72);line(24,72,72,24);break;
        case 12: cairo_move_to(c,29,14);cairo_line_to(c,80,48);cairo_line_to(c,29,82);cairo_fill(c);break;
        case 13: cairo_set_line_width(c,14);line(32,20,32,76);line(64,20,64,76);break;
        case 16: case 23:
            for(int j=0;j<4;j++) {
                int a=i==16?16:36,b=52-a;
                line(a,a,b,a); line(a,a,a,b);
                cairo_translate(c,96,0);cairo_rotate(c,M_PI/2);
            }break;
        case 17: ring(48,48,34);line(48,44,48,65);ring(48,30,2);break;
        case 18: line(48,13,48,60);line(28,40,48,60);line(68,40,48,60);line(16,78,80,78);break;
        case 19: for(int j=0;j<3;j++){cairo_rectangle(c,16+39*(j%2),16+39*(j/2),24,24);cairo_stroke(c);}line(56,56,66,56);line(77,66,77,80);line(56,77,62,77);break;
        case 20: line(44,16,16,16);line(16,16,16,80);line(16,80,44,80);line(39,48,82,48);line(64,30,82,48);line(64,66,82,48);break;
        case 21: case 22: {
            int n=i-19,w=72/n;
            for(int x=0;x<n;x++)for(int y=0;y<n;y++){cairo_rectangle(c,15+x*w,15+y*w,w-6,w-6);cairo_fill(c);}break;
        }
        case 24: line(58,18,28,48);line(28,48,58,78);break;
        default: if(i==14){cairo_translate(c,96,0);cairo_scale(c,-1,1);}for(int x=16;x<60;x+=32){line(x,21,x+26,48);line(x,75,x+26,48);}
        }
        char path[120];snprintf(path,sizeof path,"native/assets/passport/icons/%s.png",names[i]);
        if(cairo_surface_write_to_png(s,path))return 1;
        cairo_destroy(c);cairo_surface_destroy(s);
    }
}
