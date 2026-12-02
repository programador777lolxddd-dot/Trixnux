/* =========================================================
 *  Trixnux v0.7.4 (Final Release Candidate)
 *  IDT + paging + ring3 + PCI + AHCI + RTL8139
 *  3D software renderer: texturas + Phong + doble buffer
 *  + Userland 64KB
 *  + Secure Syscalls (Full PDE/PTE Page Table Walk)
 *  + PCI rw Fixed
 *  + AHCI MMIO Volatile & ST Bit Fixed
 *  + PMM Free & AHCI Static DMA (No Memory Leaks)
 *  + Userland Teardown (Unmap & Free Memory)
 *  + Exception Safe Loader (OOM Handling & Rollback)
 *  + AHCI Hardware Error Checking (TFES)
 *  + Column-Major Matrix Multiplication (m4mul)
 *  + Multiboot Memory Map Parsing (No Reserved Overwrites)
 * ========================================================= */
typedef unsigned char      u8;
typedef unsigned short     u16;
typedef unsigned int       u32;
typedef unsigned long long u64; /* <-- FIX APLICADO AQUÍ */

#define NULL ((void*)0)
#define FB_W 800
#define FB_H 600
#define CH_W 16
#define CH_H 16

/* --- Memoria del userland --- */
#define USER_CODE_VADDR  0x40000000u
#define USER_CODE_MAX    (64u * 1024u)   /* 64 KB de código */
#define USER_STACK_VADDR 0x40800000u     /* stack lejos del código */
#define USER_STACK_TOP   0x40801000u

/* Limites teoricos para validacion rapida */
#define USER_MIN_ADDR    0x40000000u
#define USER_MAX_ADDR    0x50000000u     

#define BACKBUF_ADDR 0x800000u
#define ZBUF_ADDR    0xA00000u

#include "font8x8.h"

/* ---------- I/O ---------- */
static inline u8  inb(u16 p){u8 v;__asm__ volatile("inb %1,%0":"=a"(v):"Nd"(p));return v;}
static inline u32 inl(u16 p){u32 v;__asm__ volatile("inl %1,%0":"=a"(v):"Nd"(p));return v;}
static inline void outb(u16 p,u8 v){__asm__ volatile("outb %0,%1"::"a"(v),"Nd"(p));}
static inline void outw(u16 p,u16 v){__asm__ volatile("outw %0,%1"::"a"(v),"Nd"(p));}
static inline void outl(u16 p,u32 v){__asm__ volatile("outl %0,%1"::"a"(v),"Nd"(p));}

/* ---------- x87 math ---------- */
static float f_sin(float x){float r;__asm__ volatile("flds %1\nfsin\nfstps %0":"=m"(r):"m"(x));return r;}
static float f_cos(float x){float r;__asm__ volatile("flds %1\nfcos\nfstps %0":"=m"(r):"m"(x));return r;}
static float f_sqrt(float x){
    if(x<=0.0f)return 0.0f;
    float r;__asm__ volatile("flds %1\nfsqrt\nfstps %0":"=m"(r):"m"(x));return r;
}
static float f_abs(float x){return x<0.0f?-x:x;}
static float f_tan(float x){
    float c=f_cos(x); if(f_abs(c)<1e-6f)return 0.0f; return f_sin(x)/c;
}

/* ---------- Framebuffer (Volatile MMIO) ---------- */
static volatile u32 g_fb=0;
static volatile u32 g_fb_pitch=0;
static volatile u32 g_fb_w=0;
static volatile u32 g_fb_h=0;
static volatile u32 g_fb_bpp=0;
static volatile int g_fb_active=0;
static u32* g_backbuf=(u32*)BACKBUF_ADDR;

static inline void fb_putpixel(int x,int y,u32 c){
    if(!g_fb_active)return;
    if(x<0||y<0||(u32)x>=g_fb_w||(u32)y>=g_fb_h)return;
    *(volatile u32*)(g_fb+y*g_fb_pitch+x*4)=c;
}
static void fb_clear(u32 c){
    if(!g_fb_active)return;
    for(u32 y=0;y<g_fb_h;y++){
        volatile u32* row=(volatile u32*)(g_fb+y*g_fb_pitch);
        for(u32 x=0;x<g_fb_w;x++)row[x]=c;
    }
}

/* Consola framebuffer */
static u32 c_row=0,c_col=0,c_cols=0,c_rows=0;
static u32 c_fg=0x00FF8800u,c_bg=0x00000000u;

static void fb_char(int px,int py,char ch,u32 fg,u32 bg){
    if(ch<32||ch>127)ch='?';
    const u8* g=font8x8[(int)ch-32];
    for(int gy=0;gy<8;gy++){
        u8 bits=g[gy];
        for(int gx=0;gx<8;gx++){
            u32 c=(bits&(1<<(7-gx)))?fg:bg;
            fb_putpixel(px+gx*2,   py+gy*2,   c);
            fb_putpixel(px+gx*2+1, py+gy*2,   c);
            fb_putpixel(px+gx*2,   py+gy*2+1, c);
            fb_putpixel(px+gx*2+1, py+gy*2+1, c);
        }
    }
}
static void fb_scroll(void){
    u32 rp=CH_H*g_fb_pitch;
    u8* src=(u8*)g_fb+rp;
    u8* dst=(u8*)g_fb;
    u32 total=(g_fb_h-CH_H)*g_fb_pitch;
    for(u32 i=0;i<total;i++)dst[i]=src[i];
    for(u32 y=g_fb_h-CH_H;y<g_fb_h;y++){
        volatile u32* row=(volatile u32*)(g_fb+y*g_fb_pitch);
        for(u32 x=0;x<g_fb_w;x++)row[x]=c_bg;
    }
}

/* VGA fallback */
static u16* vga=(u16*)0xB8000;
static u32 v_row=0,v_col=0;static u8 v_color=0x0A;
static void v_clear(void){for(u32 i=0;i<80*25;i++)vga[i]=(v_color<<8)|' ';v_row=v_col=0;}
static void v_putc(char c){
    if(c=='\n'){v_col=0;v_row++;}
    else if(c=='\r'){v_col=0;}
    else{vga[v_row*80+v_col]=(v_color<<8)|(u8)c;if(++v_col>=80){v_col=0;v_row++;}}
    if(v_row>=25){
        for(u32 i=0;i<80*24;i++)vga[i]=vga[i+80];
        for(u32 i=0;i<80;i++)vga[24*80+i]=(v_color<<8)|' ';
        v_row=24;
    }
}

static void clear(void){
    if(g_fb_active){fb_clear(c_bg);c_row=c_col=0;}
    else v_clear();
}
static void putc(char c){
    if(!g_fb_active){v_putc(c);return;}
    if(c=='\n'){c_col=0;c_row++;}
    else if(c=='\r'){c_col=0;}
    else if(c=='\b'){
        if(c_col){c_col--;fb_char((int)c_col*CH_W,(int)c_row*CH_H,' ',c_fg,c_bg);}
    }
    else{
        fb_char((int)c_col*CH_W,(int)c_row*CH_H,c,c_fg,c_bg);
        if(++c_col>=c_cols){c_col=0;c_row++;}
    }
    if(c_row>=c_rows){fb_scroll();c_row=c_rows-1;}
}
static void print(const char*s){while(*s)putc(*s++);}
static void print_int(int n){
    if(!n){putc('0');return;}
    if(n<0){putc('-');n=-n;}
    char b[12];int i=0;while(n){b[i++]='0'+(n%10);n/=10;}
    while(i)putc(b[--i]);
}
static void print_hex(u32 n){
    static const char*h="0123456789ABCDEF";print("0x");
    for(int i=28;i>=0;i-=4)putc(h[(n>>i)&0xF]);
}
static void print_hex2(u8 n){
    static const char*h="0123456789ABCDEF";
    putc(h[(n>>4)&0xF]);putc(h[n&0xF]);
}
static int strcmp(const char*a,const char*b){while(*a&&*a==*b){a++;b++;}return(u8)*a-(u8)*b;}
static int strlen(const char*s){int n=0;while(*s++)n++;return n;}
static int atoi(const char*s){
    int n=0,sg=1;while(*s==' ')s++;
    if(*s=='-'){sg=-1;s++;}else if(*s=='+')s++;
    while(*s>='0'&&*s<='9')n=n*10+(*s++-'0');return n*sg;
}

/* =========================================================
 *  GDT + TSS
 * ========================================================= */
typedef struct __attribute__((packed)){u16 lim;u16 blo;u8 bmid;u8 acc;u8 gran;u8 bhi;} gdt_e;
typedef struct __attribute__((packed)){u16 lim;u32 base;} gdt_p;
typedef struct __attribute__((packed)){
    u32 prev_tss,esp0,ss0,esp1,ss1,esp2,ss2,cr3,eip,eflags,eax,ecx,edx,ebx,esp,ebp,esi,edi;
    u32 es,cs,ss,ds,fs,gs,ldt;u16 trap;u16 iomap_base;
} tss_t;
static gdt_e gdt[6];static gdt_p gdtp;static tss_t tss;
extern void gdt_flush(u32);
extern void tss_flush(void);
static void gdt_set(int i,u32 b,u32 l,u8 a,u8 g){
    gdt[i].blo=b&0xFFFF;gdt[i].bmid=(b>>16)&0xFF;gdt[i].bhi=(b>>24)&0xFF;
    gdt[i].lim=l&0xFFFF;gdt[i].gran=((l>>16)&0x0F)|(g&0xF0);gdt[i].acc=a;
}
static void gdt_init(void){
    gdtp.lim=sizeof(gdt)-1;gdtp.base=(u32)gdt;
    gdt_set(0,0,0,0,0);
    gdt_set(1,0,0xFFFFF,0x9A,0xCF);
    gdt_set(2,0,0xFFFFF,0x92,0xCF);
    gdt_set(3,0,0xFFFFF,0xFA,0xCF);
    gdt_set(4,0,0xFFFFF,0xF2,0xCF);
    gdt_set(5,(u32)&tss,sizeof(tss)-1,0x89,0x00);
    for(u32 i=0;i<sizeof(tss);i++)((u8*)&tss)[i]=0;
    tss.ss0=0x10;tss.iomap_base=sizeof(tss);
    gdt_flush((u32)&gdtp);tss_flush();
}

/* =========================================================
 *  IDT
 * ========================================================= */
typedef struct __attribute__((packed)){u16 blo;u16 sel;u8 z;u8 fl;u16 bhi;} idt_e;
typedef struct __attribute__((packed)){u16 lim;u32 base;} idt_p;
static idt_e idt[256];static idt_p idtp;
extern void idt_load(u32);
#define ISR(n) extern void isr##n(void)
ISR(0);ISR(1);ISR(2);ISR(3);ISR(4);ISR(5);ISR(6);ISR(7);
ISR(8);ISR(9);ISR(10);ISR(11);ISR(12);ISR(13);ISR(14);ISR(15);
ISR(16);ISR(17);ISR(18);ISR(19);ISR(20);ISR(21);ISR(22);ISR(23);
ISR(24);ISR(25);ISR(26);ISR(27);ISR(28);ISR(29);ISR(30);ISR(31);
ISR(32);ISR(33);ISR(34);ISR(35);ISR(36);ISR(37);ISR(38);ISR(39);
ISR(40);ISR(41);ISR(42);ISR(43);ISR(44);ISR(45);ISR(46);ISR(47);
ISR(128);
static void idt_set(int i,u32 h,u16 s,u8 f){
    idt[i].blo=h&0xFFFF;idt[i].bhi=(h>>16)&0xFFFF;idt[i].sel=s;idt[i].z=0;idt[i].fl=f;
}
static void idt_init(void){
    idtp.lim=sizeof(idt)-1;idtp.base=(u32)idt;
    for(int i=0;i<256;i++)idt_set(i,0,0,0);
    u32 exc[]={(u32)isr0,(u32)isr1,(u32)isr2,(u32)isr3,(u32)isr4,(u32)isr5,(u32)isr6,(u32)isr7,
               (u32)isr8,(u32)isr9,(u32)isr10,(u32)isr11,(u32)isr12,(u32)isr13,(u32)isr14,(u32)isr15,
               (u32)isr16,(u32)isr17,(u32)isr18,(u32)isr19,(u32)isr20,(u32)isr21,(u32)isr22,(u32)isr23,
               (u32)isr24,(u32)isr25,(u32)isr26,(u32)isr27,(u32)isr28,(u32)isr29,(u32)isr30,(u32)isr31};
    for(int i=0;i<32;i++)idt_set(i,exc[i],0x08,0x8E);
    u32 irq[]={(u32)isr32,(u32)isr33,(u32)isr34,(u32)isr35,(u32)isr36,(u32)isr37,(u32)isr38,(u32)isr39,
               (u32)isr40,(u32)isr41,(u32)isr42,(u32)isr43,(u32)isr44,(u32)isr45,(u32)isr46,(u32)isr47};
    for(int i=0;i<16;i++)idt_set(32+i,irq[i],0x08,0x8E);
    idt_set(0x80,(u32)isr128,0x08,0xEE);
    idt_load((u32)&idtp);
}

/* =========================================================
 *  PIC + teclado
 * ========================================================= */
static void pic_remap(void){
    outb(0x20,0x11);outb(0xA0,0x11);
    outb(0x21,0x20);outb(0xA1,0x28);
    outb(0x21,0x04);outb(0xA1,0x02);
    outb(0x21,0x01);outb(0xA1,0x01);
    outb(0x21,0xFD);outb(0xA1,0xFF);
}
static void pic_eoi(int irq){
    if(irq>=8)outb(0xA0,0x20);
    outb(0x20,0x20);
}
static const char kc_lo[128]={
    0,27,'1','2','3','4','5','6','7','8','9','0','-','=','\b','\t',
    'q','w','e','r','t','y','u','i','o','p','[',']','\n',
    0,'a','s','d','f','g','h','j','k','l',';','\'','`',
    0,'\\','z','x','c','v','b','n','m',',','.','/',0,'*',0,' '};
static const char kc_hi[128]={
    0,27,'!','@','#','$','%','^','&','*','(',')','_','+','\b','\t',
    'Q','W','E','R','T','Y','U','I','O','P','{','}','\n',
    0,'A','S','D','F','G','H','J','K','L',':','"','~',
    0,'|','Z','X','C','V','B','N','M','<','>','?',0,'*',0,' '};
static int shift=0,caps=0;
static volatile char kbuf[256];static volatile int kh=0,kt=0;
static void kbd_irq(void){
    u8 sc=inb(0x60);
    if(sc==0x2A||sc==0x36){shift=1;return;}
    if(sc==0xAA||sc==0xB6){shift=0;return;}
    if(sc==0x3A){caps=!caps;return;}
    if(sc&0x80)return;
    char b=kc_lo[sc],c;
    if(b>='a'&&b<='z')c=(caps^shift)?kc_hi[sc]:b;
    else              c=shift?kc_hi[sc]:b;
    if(c){kbuf[kh]=c;kh=(kh+1)%256;}
}
static char getchar_(void){
    while(kh==kt)__asm__ volatile("sti; hlt");
    char c=kbuf[kt];kt=(kt+1)%256;return c;
}
static void readline(char*buf,int max){
    int i=0;
    while(i<max-1){
        char c=getchar_();
        if(c=='\n'){putc('\n');break;}
        if(c=='\b'){if(i){i--;putc('\b');}}
        else if(c>=32&&c<127){putc(c);buf[i++]=c;}
    }
    buf[i]=0;
}

/* =========================================================
 *  Paging + PMM (CON MULTIBOOT MMAP)
 * ========================================================= */
static u32 page_dir[1024] __attribute__((aligned(4096)));
static u32 page_tbl[32][1024] __attribute__((aligned(4096)));   /* 128 MB identity */
static u8  pmm_bitmap[4096];
static u32 pmm_max_pages=0;

static void paging_init(void){
    for(int i=0;i<1024;i++)page_dir[i]=0x2;
    for(int i=0;i<32;i++){
        for(int j=0;j<1024;j++)
            page_tbl[i][j]=((u32)i*0x400000u+(u32)j*0x1000u)|0x3;
        page_dir[i]=((u32)page_tbl[i])|0x3;
    }
    __asm__ volatile("mov %0,%%cr3"::"r"(page_dir));
    u32 cr0;__asm__ volatile("mov %%cr0,%0":"=r"(cr0));
    cr0|=0x80000000;__asm__ volatile("mov %0,%%cr0"::"r"(cr0));
}

typedef struct {
    u32 size;
    u64 addr;
    u64 len;
    u32 type;
} __attribute__((packed)) mmap_entry_t;

static void pmm_init(u32 mem_kb, u32 mmap_addr, u32 mmap_length, u32 mod_start, u32 mod_end){
    u32 max_kb = 128 * 1024;
    if (mem_kb > max_kb) mem_kb = max_kb;
    pmm_max_pages = mem_kb / 4;
    if (pmm_max_pages > (4096 * 8)) pmm_max_pages = 4096 * 8;

    /* Inicializar todo como OCUPADO */
    for(u32 i = 0; i < sizeof(pmm_bitmap); i++) pmm_bitmap[i] = 0xFF;

    /* Marcar como LIBRE solo las regiones tipo 1 del Mapa de Memoria de Multiboot */
    u8* p = (u8*)mmap_addr;
    u32 remaining = mmap_length;
    
    while (remaining >= 20) {
        mmap_entry_t* e = (mmap_entry_t*)p;
        u32 entry_size = e->size + 4;
        if (entry_size < 24) break; 
        
        if (e->type == 1) { /* RAM Disponible */
            u64 base = e->addr;
            u64 end = base + e->len;
            
            if (base < 0x100000000ULL) {
                if (end > 0x100000000ULL) end = 0x100000000ULL;
                
                u32 start_page = (u32)(base >> 12);
                u32 end_page = (u32)((end + 0xFFF) >> 12);
                if (end_page > pmm_max_pages) end_page = pmm_max_pages;
                
                for(u32 page = start_page; page < end_page; page++) {
                    pmm_bitmap[page/8] &= ~(1 << (page%8));
                }
            }
        }
        p += entry_size;
        if (remaining >= entry_size) remaining -= entry_size;
        else break;
    }

    /* Reservar regiones críticas */
    // 1. Primeros 16 MB (BIOS, Kernel, Page Tables, Buffers estáticos)
    for(u32 i = 0; i < 4096; i++) { 
        if (i < pmm_max_pages) pmm_bitmap[i/8] |= (1 << (i%8));
    }
    
    // 2. Módulos cargados por GRUB
    if (mod_start && mod_end) {
        u32 start = mod_start >> 12;
        u32 end = (mod_end + 0xFFF) >> 12;
        if (end > pmm_max_pages) end = pmm_max_pages;
        for(u32 page = start; page < end; page++) {
            pmm_bitmap[page/8] |= (1 << (page%8));
        }
    }
}

static u32 pmm_alloc(void){
    for(u32 i = 4096; i < pmm_max_pages; i++) {
        if(!(pmm_bitmap[i/8] & (1 << (i%8)))) {
            pmm_bitmap[i/8] |= (1 << (i%8));
            return i * 0x1000;
        }
    }
    return 0;
}

static void pmm_free(u32 phys_addr){
    if(!phys_addr) return;
    u32 page = phys_addr / 0x1000;
    if(page < 4096 || page >= pmm_max_pages) return; 
    pmm_bitmap[page / 8] &= ~(1 << (page % 8));
}

static int map_page(u32 v,u32 p,u32 fl){
    u32 pdi=v>>22,pti=(v>>12)&0x3FF;
    if(!(page_dir[pdi]&1)){
        u32 pt=pmm_alloc();
        if(!pt) return -1; 
        u32*ptr=(u32*)pt;
        for(int i=0;i<1024;i++)ptr[i]=0;
        page_dir[pdi]=pt|0x7;
    }
    u32*pt=(u32*)(page_dir[pdi]&0xFFFFF000);
    pt[pti]=(p&0xFFFFF000)|(fl&0xFFF);
    __asm__ volatile("invlpg (%0)"::"r"(v):"memory");
    return 0;
}

static void unmap_page(u32 vaddr){
    u32 pdi = vaddr >> 22;
    u32 pti = (vaddr >> 12) & 0x3FF;
    if(!(page_dir[pdi] & 1)) return;
    
    u32* pt = (u32*)(page_dir[pdi] & 0xFFFFF000);
    u32 pte = pt[pti];
    if(pte & 1){
        u32 phys = pte & 0xFFFFF000;
        pmm_free(phys);
        pt[pti] = 0;
        __asm__ volatile("invlpg (%0)"::"r"(vaddr):"memory");
    }
}

/* =========================================================
 *  Recuperacion de fallo de usuario
 * ========================================================= */
static u32 g_rec_esp=0,g_rec_ebp=0,g_rec_eip=0;
static u8  kernel_user_stack[8192] __attribute__((aligned(16)));
static volatile int user_running=0;
static u32 g_user_code_pages=0;
extern void recover_to_shell(u32 esp,u32 ebp,u32 eip) __attribute__((noreturn));

typedef struct{
    u32 ds,edi,esi,ebp,esp,ebx,edx,ecx,eax;
    u32 int_no,err_code;
    u32 eip,cs,eflags,useresp,ss;
} regs_t;

static void run_user_program(u32 entry,u32 user_esp);

static void cleanup_userland(void){
    if(g_user_code_pages > 0) {
        for(u32 i=0; i<g_user_code_pages; i++){
            unmap_page(USER_CODE_VADDR + i*0x1000);
        }
    }
    unmap_page(USER_STACK_VADDR);
    g_user_code_pages = 0;
}

static int is_page_mapped(u32 vaddr, int write_access) {
    u32 pdi = vaddr >> 22;
    u32 pti = (vaddr >> 12) & 0x3FF;
    
    u32 pde = page_dir[pdi];
    if (!(pde & 1)) return 0;
    if (!(pde & 4)) return 0;
    if (write_access && !(pde & 2)) return 0;
    
    u32* pt = (u32*)(pde & 0xFFFFF000);
    u32 pte = pt[pti];
    
    if (!(pte & 1)) return 0;
    if (!(pte & 4)) return 0;
    if (write_access && !(pte & 2)) return 0;
    
    return 1;
}

static int is_user_range(u32 ptr, u32 size, int write_access) {
    if (size == 0) return 0;
    if (ptr < USER_MIN_ADDR) return 0;
    if (ptr + size < ptr) return 0;
    if (ptr + size > USER_MAX_ADDR) return 0;

    u32 start = ptr & 0xFFFFF000;
    u32 end = (ptr + size - 1) & 0xFFFFF000;

    for (u32 page = start; page <= end; page += 0x1000) {
        if (!is_page_mapped(page, write_access)) return 0; 
    }
    return 1;
}

void isr_dispatch(regs_t*r){
    u32 intno=r->int_no;
    if(intno<32){
        int user_fault=(r->cs&3)==3;
        const char*names[]={"#DE","#DB","NMI","#BP","#OF","#BR","#UD","#NM",
            "#DF","CSO","#TS","#NP","#SS","#GP","#PF","RES",
            "#MF","#AC","#MC","#XM","#VE","#CP","","","","","","","","","",""};
        print("\n[EXC] ");print(names[intno]);
        print(" int=");print_int((int)intno);
        print(" eip=");print_hex(r->eip);
        if(intno==14){u32 cr2;__asm__ volatile("mov %%cr2,%0":"=r"(cr2));
            print(" cr2=");print_hex(cr2);}
        putc('\n');
        if(user_fault&&user_running){
            print("[kernel] fault en user, volviendo a shell.\n");
            user_running=0;
            cleanup_userland(); 
            recover_to_shell(g_rec_esp,g_rec_ebp,g_rec_eip);
        }
        print("[kernel] FALTA FATAL en ring 0. Sistema detenido.\n");
        while(1)__asm__ volatile("cli; hlt");
    }
    if(intno>=32&&intno<48){
        int irq=(int)intno-32;
        if(irq==1)kbd_irq();
        pic_eoi(irq);return;
    }
    if(intno==0x80){
        u32 nr=r->eax;
        if(nr==0){ 
            u32 addr = r->ebx;
            u32 len = 0;
            while(len < 4096) {
                if(!is_user_range(addr + len, 1, 0)) { r->eax = (u32)-1; return; }
                char c = *(const char*)(addr + len);
                if(c == 0) break;
                putc(c); len++;
            }
            r->eax = len;
        }
        else if(nr==1){
            print("[kernel] programa de usuario finalizado.\n");
            user_running=0;
            cleanup_userland(); 
            recover_to_shell(g_rec_esp,g_rec_ebp,g_rec_eip);
        }
        else if(nr==2){ 
            u32 addr = r->ebx;
            u32 max = r->ecx;
            if(max == 0) { r->eax = 0; return; }
            if(max > 4096) max = 4096;
            if(!is_user_range(addr, max, 1)) { r->eax = (u32)-1; return; }
            char* buf = (char*)addr;
            u32 i = 0;
            while(i < max - 1){
                char c = getchar_();
                if(c == '\n'){ putc('\n'); break; }
                if(c == '\b'){ if(i){ i--; putc('\b'); } }
                else if(c >= 32 && c < 127){ putc(c); buf[i++] = c; }
            }
            buf[i] = 0;
            r->eax = i;
        }
    }
}

static void run_user_program(u32 entry,u32 user_esp){
    tss.esp0=(u32)(kernel_user_stack+sizeof(kernel_user_stack)-16);
    user_running=1;
    u32 eflags=0x202;
    __asm__ volatile(
        "mov $0x23,%%ax\n""mov %%ax,%%ds\n""mov %%ax,%%es\n"
        "mov %%ax,%%fs\n""mov %%ax,%%gs\n"
        "push $0x23\n""push %1\n""push %2\n""push $0x1B\n""push %0\n""iret\n"
        ::"r"(entry),"r"(user_esp),"r"(eflags):"eax","memory");
}

/* =========================================================
 *  PCI
 * ========================================================= */
typedef struct{
    u8 bus,slot,func;u16 vendor,device;
    u8 cls,subcls,prog_if,rev;
    u32 bar[6];
} pci_dev;
static u32 pci_rd32(u8 b,u8 s,u8 f,u8 o){
    u32 a=0x80000000u|((u32)b<<16)|((u32)s<<11)|((u32)f<<8)|(o&0xFC);
    outl(0xCF8,a);return inl(0xCFC);
}
static u16 pci_rd16(u8 b,u8 s,u8 f,u8 o){
    u32 val = pci_rd32(b,s,f,o);
    return (u16)((val >> ((o & 2) * 8)) & 0xFFFF);
}
static int pci_scan(pci_dev*out,int max){
    int n=0;
    for(u32 bus=0;bus<256;bus++)
    for(u32 slot=0;slot<32;slot++)
    for(u32 fn=0;fn<8;fn++){
        u16 v=pci_rd16((u8)bus,(u8)slot,(u8)fn,0x00);
        if(v==0xFFFF)continue;
        if(n>=max)return n;
        pci_dev*d=&out[n++];
        d->bus=(u8)bus;d->slot=(u8)slot;d->func=(u8)fn;
        d->vendor=v; d->device=pci_rd16((u8)bus,(u8)slot,(u8)fn,0x02);
        u32 c=pci_rd32((u8)bus,(u8)slot,(u8)fn,0x08);
        d->rev=(u8)c;d->prog_if=(u8)(c>>8);
        d->subcls=(u8)(c>>16);d->cls=(u8)(c>>24);
        for(int i=0;i<6;i++) d->bar[i]=pci_rd32((u8)bus,(u8)slot,(u8)fn,(u8)(0x10+i*4));
    }
    return n;
}

/* =========================================================
 *  AHCI
 * ========================================================= */
typedef struct __attribute__((packed)){
    u32 clb,clbu,fb,fbu,is_,ie,cmd,rsv0,tfd,sig,ssts,sctl,serr,sact,ci,sntf,fbs,rsv1[11],vendor[4];
} hba_port;
typedef struct __attribute__((packed)){
    u32 cap,ghc,is_,pi,vs,ccc_ctl,ccc_pts,em_loc,em_ctl,cap2,bohc;
    u8  rsv[0xA0-0x2C];u8 vendor[0x100-0xA0];
    hba_port ports[32];
} hba_mem;
typedef struct __attribute__((packed)){u32 dw0,prdbc,ctba,ctbau,rsv[4];} hba_cmd_header;
typedef struct __attribute__((packed)){u32 dba,dbau,rsv0,dbc;} hba_prdt;

static volatile hba_mem* g_ahci=NULL;
static int g_port=-1;
static u32 g_ahci_ct_phys=0;
static u32 g_ahci_data_phys=0;

static int ahci_init(pci_dev*d){
    u32 bar5=d->bar[5]&0xFFFFFFF0u;
    if(!bar5)return -1;

    u32 start_pdi = bar5 >> 22;
    u32 end_pdi = (bar5 + 0x2000 - 1) >> 22;
    for(u32 pdi = start_pdi; pdi <= end_pdi; pdi++){
        if(!(page_dir[pdi]&1)){
            u32 pt=pmm_alloc();
            if(!pt)return -1;
            for(int i=0;i<1024;i++)
                ((u32*)pt)[i]=((pdi<<22)|((u32)i<<12))|0x3;
            page_dir[pdi]=pt|0x3;
        }
    }
    __asm__ volatile("mov %0,%%cr3"::"r"(page_dir));

    g_ahci=(hba_mem*)bar5;
    g_ahci->ghc|=(1u<<31);

    for(int p=0;p<32;p++){
        if(!(g_ahci->pi&(1u<<p)))continue;
        volatile hba_port* port=&g_ahci->ports[p];
        if((port->ssts&0xF)!=3)continue;
        if(port->sig!=0x00000101)continue;
        
        g_ahci_ct_phys = pmm_alloc();
        g_ahci_data_phys = pmm_alloc();
        if(!g_ahci_ct_phys || !g_ahci_data_phys) return -1;

        u32 clb=pmm_alloc(),fis=pmm_alloc();
        if(!clb||!fis)return -1;
        for(u32 i=0;i<4096;i++){((u8*)clb)[i]=0;((u8*)fis)[i]=0;}
        
        port->clb=clb;port->fb=fis;
        port->ie=0;
        port->cmd |= 0x10; /* FRE */
        port->cmd |= 0x01; /* ST */
        port->serr=0xFFFFFFFFu;
        g_port=p;
        return 0;
    }
    return -1;
}

static int ahci_read_sector(u32 lba,u8*out){
    if(g_port<0)return -1;
    volatile hba_port* port=&g_ahci->ports[g_port];
    u8*ct=(u8*)g_ahci_ct_phys;
    u8*data=(u8*)g_ahci_data_phys;
    
    for(u32 i=0;i<4096;i++){ct[i]=0;data[i]=0;}
    
    hba_cmd_header*ch=(hba_cmd_header*)port->clb;
    ch->dw0=5|(1u<<16);
    ch->prdbc=0;
    ch->ctba=g_ahci_ct_phys;
    ch->ctbau=0;
    
    u8*fis=ct;
    fis[0]=0x27;fis[1]=0x80;fis[2]=0x25;fis[3]=0;
    fis[4]=(u8)(lba&0xFF);fis[5]=(u8)((lba>>8)&0xFF);fis[6]=(u8)((lba>>16)&0xFF);
    fis[7]=0x40;fis[8]=(u8)((lba>>24)&0xFF);fis[12]=1;
    
    hba_prdt*pd=(hba_prdt*)(ct+128);
    pd->dba=g_ahci_data_phys;
    pd->dbau=0;
    pd->dbc=511|(1u<<31);
    
    port->is_ = 0xFFFFFFFF;
    port->ci = 1;
    
    for(int i=0;i<2000000;i++){
        if(!(port->ci&1)) break;
        if(i==1999999){
            print("[AHCI] Timeout leyendo sector\n");
            return -1;
        }
    }
    
    if(port->is_ & (1u << 30)){
        print("[AHCI] Error de hardware (TFES)\n");
        port->is_ = 0xFFFFFFFF;
        return -1;
    }
    
    for(int i=0;i<512;i++)out[i]=data[i];
    return 0;
}

/* =========================================================
 *  RTL8139
 * ========================================================= */
static u16 g_nic_io=0;static u8 g_mac[6];
static int rtl8139_init(pci_dev*d){
    g_nic_io=d->bar[0]&0xFFFC;if(!g_nic_io)return -1;
    outb((u16)(g_nic_io+0x52),0x00);outb((u16)(g_nic_io+0x37),0x10);
    while(inb((u16)(g_nic_io+0x37))&0x10);
    for(int i=0;i<6;i++)g_mac[i]=inb((u16)(g_nic_io+i));
    outw((u16)(g_nic_io+0x3C),0x0000);outl((u16)(g_nic_io+0x44),0xF);
    outb((u16)(g_nic_io+0x37),0x0C);
    return 0;
}

/* =========================================================
 *  Estado global
 * ========================================================= */
static u32 g_mod_start=0,g_mod_end=0;
static u32 g_mem_lower=0,g_mem_upper=0;
static u32 g_mmap_addr=0,g_mmap_length=0;
static pci_dev g_pci[64];static int g_pci_n=0;

/* =========================================================
 *  VBE framebuffer
 * ========================================================= */
static void fb_init(u32 mbi){
    u32*m=(u32*)mbi;
    if(!(m[0]&(1u<<12)))return;
    u8*p=(u8*)mbi+0x58;
    u32 fb_addr=*(u32*)(p+0);
    u32 fb_pitch=*(u32*)(p+8);
    u32 fb_w=*(u32*)(p+12);
    u32 fb_h=*(u32*)(p+16);
    u32 fb_bpp=*(u8*)(p+20);
    if(fb_bpp!=32||!fb_addr||!fb_w||!fb_h)return;
    u32 fb_size=fb_pitch*fb_h;
    u32 start_pdi=fb_addr>>22;
    u32 end_pdi=(fb_addr+fb_size-1)>>22;
    for(u32 pdi=start_pdi;pdi<=end_pdi;pdi++){
        if(!(page_dir[pdi]&1)){
            u32 pt=pmm_alloc();
            if(!pt)return;
            for(int i=0;i<1024;i++)
                ((u32*)pt)[i]=((pdi<<22)|((u32)i<<12))|0x3;
            page_dir[pdi]=pt|0x3;
        }
    }
    __asm__ volatile("mov %0,%%cr3"::"r"(page_dir));
    g_fb=fb_addr;g_fb_pitch=fb_pitch;g_fb_w=fb_w;g_fb_h=fb_h;g_fb_bpp=fb_bpp;
    g_fb_active=1;
    c_cols=g_fb_w/CH_W;
    c_rows=g_fb_h/CH_H;
    fb_clear(0x00000000);
}

/* =========================================================
 *  3D types
 * ========================================================= */
typedef struct{float x,y,z;}    vec3;
typedef struct{float u,v;}      vec2;
typedef struct{float x,y,z,w;}  vec4;
typedef struct{float m[16];}    mat4;
typedef struct{ vec3 pos; vec3 normal; vec2 uv; } vertex;
typedef struct{ u32* pixels; int width; int height; } texture;

typedef struct{
    float x,y,z;
    float inv_w;
    float u_ow,v_ow;
    vec3  n_ow;
    vec3  wp_ow;
} sv;

/* vec3 */
static vec3 v3(float x,float y,float z){vec3 r={x,y,z};return r;}
static vec3 v3add(vec3 a,vec3 b){return v3(a.x+b.x,a.y+b.y,a.z+b.z);}
static vec3 v3sub(vec3 a,vec3 b){return v3(a.x-b.x,a.y-b.y,a.z-b.z);}
static float v3dot(vec3 a,vec3 b){return a.x*b.x+a.y*b.y+a.z*b.z;}
static vec3 v3cross(vec3 a,vec3 b){return v3(a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x);}
static vec3 v3norm(vec3 a){
    float l=v3dot(a,a);
    if(l<1e-6f)return v3(0,0,0);
    float inv=1.0f/f_sqrt(l);
    return v3(a.x*inv,a.y*inv,a.z*inv);
}

/* mat4 */
static mat4 m4mul(mat4 a,mat4 b){
    mat4 c={0};
    for(int col=0;col<4;col++){
        for(int row=0;row<4;row++){
            for(int k=0;k<4;k++){
                c.m[col*4+row] += a.m[k*4+row] * b.m[col*4+k];
            }
        }
    }
    return c;
}
static vec4 m4v4(mat4 m,vec4 v){
    vec4 r;
    r.x=m.m[0]*v.x+m.m[4]*v.y+m.m[8] *v.z+m.m[12]*v.w;
    r.y=m.m[1]*v.x+m.m[5]*v.y+m.m[9] *v.z+m.m[13]*v.w;
    r.z=m.m[2]*v.x+m.m[6]*v.y+m.m[10]*v.z+m.m[14]*v.w;
    r.w=m.m[3]*v.x+m.m[7]*v.y+m.m[11]*v.z+m.m[15]*v.w;
    return r;
}
static mat4 m4id(void){mat4 r={{1,0,0,0, 0,1,0,0, 0,0,1,0, 0,0,0,1}};return r;}
static mat4 m4rotY(float a){
    float c=f_cos(a),s=f_sin(a);
    mat4 m={{c,0,-s,0, 0,1,0,0, s,0,c,0, 0,0,0,1}};return m;
}
static mat4 m4rotX(float a){
    float c=f_cos(a),s=f_sin(a);
    mat4 m={{1,0,0,0, 0,c,s,0, 0,-s,c,0, 0,0,0,1}};return m;
}
static mat4 m4persp(float fov,float aspect,float near,float far){
    float f=1.0f/f_tan(fov*0.5f);
    mat4 m={0};
    m.m[0]=f/aspect;m.m[5]=f;
    m.m[10]=(far+near)/(near-far);
    m.m[11]=-1.0f;
    m.m[14]=2.0f*far*near/(near-far);
    return m;
}
static mat4 m4lookAt(vec3 eye,vec3 target,vec3 up){
    vec3 f=v3norm(v3sub(target,eye));
    vec3 s=v3norm(v3cross(f,up));
    vec3 u=v3cross(s,f);
    mat4 m={{s.x,u.x,-f.x,0,
             s.y,u.y,-f.y,0,
             s.z,u.z,-f.z,0,
             -v3dot(s,eye),-v3dot(u,eye),v3dot(f,eye),1}};
    return m;
}

/* =========================================================
 *  Texturas procedurales
 * ========================================================= */
#define TEX_W 64
#define TEX_H 64
static u32 tex_wood[TEX_W*TEX_H];
static u32 tex_checker[TEX_W*TEX_H];
static texture tx_wood={tex_wood,TEX_W,TEX_H};
static texture tx_checker={tex_checker,TEX_W,TEX_H};

static void gen_textures(void){
    for(int y=0;y<TEX_H;y++){
        for(int x=0;x<TEX_W;x++){
            float fx=(float)x/(float)TEX_W;
            float fy=(float)y/(float)TEX_H;
            float s=f_sin(fx*24.0f + f_sin(fy*8.0f)*2.0f)*0.5f+0.5f;
            u8 r=(u8)(150+s*100);
            u8 g=(u8)(80+s*70);
            u8 b=(u8)(25+s*35);
            tex_wood[y*TEX_W+x]=((u32)r<<16)|((u32)g<<8)|(u32)b;

            u32 col=(((x/8)^(y/8))&1)?0xFFFFFFFFu:0xFF505050u;
            tex_checker[y*TEX_W+x]=col;
        }
    }
}
static u32 tex_sample(texture*t,float u,float v){
    int x=(int)(u*(float)t->width);
    int y=(int)(v*(float)t->height);
    x%=t->width;if(x<0)x+=t->width;
    y%=t->height;if(y<0)y+=t->height;
    return t->pixels[y*t->width+x];
}

/* =========================================================
 *  Iluminacion Phong
 * ========================================================= */
static vec3 g_light_dir;
static vec3 g_light_color;
static vec3 g_ambient_color;
static vec3 g_camera_pos;

static u32 shade_fragment(texture*tex,vec2 uv,vec3 n,vec3 wp){
    u32 texel=tex_sample(tex,uv.u,uv.v);
    float tr=(float)((texel>>16)&0xFF)/255.0f;
    float tg=(float)((texel>> 8)&0xFF)/255.0f;
    float tb=(float)( texel      &0xFF)/255.0f;
    n=v3norm(n);
    vec3 L=g_light_dir;
    vec3 V=v3norm(v3sub(g_camera_pos,wp));
    vec3 H=v3norm(v3add(L,V));
    float ndotl=v3dot(n,L);if(ndotl<0.0f)ndotl=0.0f;
    float ndoth=v3dot(n,H);if(ndoth<0.0f)ndoth=0.0f;
    float spec=1.0f;
    for(int i=0;i<16;i++)spec*=ndoth;
    float r=tr*(g_ambient_color.x+g_light_color.x*ndotl)+spec*0.5f;
    float g=tg*(g_ambient_color.y+g_light_color.y*ndotl)+spec*0.5f;
    float b=tb*(g_ambient_color.z+g_light_color.z*ndotl)+spec*0.5f;
    if(r>1.0f)r=1.0f;if(g>1.0f)g=1.0f;if(b>1.0f)b=1.0f;
    return ((u32)(r*255.0f)<<16)|((u32)(g*255.0f)<<8)|(u32)(b*255.0f);
}

/* =========================================================
 *  Vertex shader
 * ========================================================= */
static sv vertex_shader(mat4 mvp,mat4 model,vertex v){
    sv out;
    vec4 clip=m4v4(mvp,(vec4){v.pos.x,v.pos.y,v.pos.z,1.0f});
    if(clip.w<0.01f){
        out.x=out.y=out.z=-1e30f;
        out.inv_w=0.0f;out.u_ow=out.v_ow=0.0f;
        out.n_ow=v3(0,0,0);out.wp_ow=v3(0,0,0);
        return out;
    }
    float iw=1.0f/clip.w;
    float nx=clip.x*iw,ny=clip.y*iw,nz=clip.z*iw;
    out.x=(nx+1.0f)*0.5f*(float)FB_W;
    out.y=(1.0f-ny)*0.5f*(float)FB_H;
    out.z=nz;
    out.inv_w=iw;
    out.u_ow=v.uv.u*iw;
    out.v_ow=v.uv.v*iw;
    vec4 n4=m4v4(model,(vec4){v.normal.x,v.normal.y,v.normal.z,0.0f});
    out.n_ow=v3(n4.x*iw,n4.y*iw,n4.z*iw);
    vec4 w4=m4v4(model,(vec4){v.pos.x,v.pos.y,v.pos.z,1.0f});
    out.wp_ow=v3(w4.x*iw,w4.y*iw,w4.z*iw);
    return out;
}

/* =========================================================
 *  Rasterizador
 * ========================================================= */
static float* zbuf=(float*)ZBUF_ADDR;

static void raster_tri_shaded(sv a,sv b,sv c,texture*tex){
    float minxf=a.x<b.x?(a.x<c.x?a.x:c.x):(b.x<c.x?b.x:c.x);
    float maxxf=a.x>b.x?(a.x>c.x?a.x:c.x):(b.x>c.x?b.x:c.x);
    float minyf=a.y<b.y?(a.y<c.y?a.y:c.y):(b.y<c.y?b.y:c.y);
    float maxyf=a.y>b.y?(a.y>c.y?a.y:c.y):(b.y>c.y?b.y:c.y);
    int minx=(int)minxf,maxx=(int)maxxf;
    int miny=(int)minyf,maxy=(int)maxyf;
    if(minx<0)minx=0;if(miny<0)miny=0;
    if(maxx>=FB_W)maxx=FB_W-1;
    if(maxy>=FB_H)maxy=FB_H-1;
    if(minx>maxx||miny>maxy)return;
    float D=(b.y-c.y)*(a.x-c.x)+(c.x-b.x)*(a.y-c.y);
    if(D==0.0f)return;
    float invD=1.0f/D;
    for(int y=miny;y<=maxy;y++){
        for(int x=minx;x<=maxx;x++){
            float px=(float)x+0.5f,py=(float)y+0.5f;
            float w0=((b.y-c.y)*(px-c.x)+(c.x-b.x)*(py-c.y))*invD;
            float w1=((c.y-a.y)*(px-c.x)+(a.x-c.x)*(py-c.y))*invD;
            float w2=1.0f-w0-w1;
            if(w0<0.0f||w1<0.0f||w2<0.0f)continue;
            float denom=w0*a.inv_w+w1*b.inv_w+w2*c.inv_w;
            if(denom<1e-10f)continue;
            float invd=1.0f/denom;
            float z=(w0*a.z*a.inv_w+w1*b.z*b.inv_w+w2*c.z*c.inv_w)*invd;
            int idx=y*FB_W+x;
            if(z>=zbuf[idx])continue;
            float u=(w0*a.u_ow+w1*b.u_ow+w2*c.u_ow)*invd;
            float v=(w0*a.v_ow+w1*b.v_ow+w2*c.v_ow)*invd;
            vec3 n;
            n.x=(w0*a.n_ow.x+w1*b.n_ow.x+w2*c.n_ow.x)*invd;
            n.y=(w0*a.n_ow.y+w1*b.n_ow.y+w2*c.n_ow.y)*invd;
            n.z=(w0*a.n_ow.z+w1*b.n_ow.z+w2*c.n_ow.z)*invd;
            vec3 wp;
            wp.x=(w0*a.wp_ow.x+w1*b.wp_ow.x+w2*c.wp_ow.x)*invd;
            wp.y=(w0*a.wp_ow.y+w1*b.wp_ow.y+w2*c.wp_ow.y)*invd;
            wp.z=(w0*a.wp_ow.z+w1*b.wp_ow.z+w2*c.wp_ow.z)*invd;
            u32 color=shade_fragment(tex,(vec2){u,v},n,wp);
            zbuf[idx]=z;
            g_backbuf[idx]=color;
        }
    }
}
static void render_tri(mat4 mvp,mat4 model,vertex v0,vertex v1,vertex v2,texture*tex){
    sv s0=vertex_shader(mvp,model,v0);
    sv s1=vertex_shader(mvp,model,v1);
    sv s2=vertex_shader(mvp,model,v2);
    if(s0.x<-1e29f||s1.x<-1e29f||s2.x<-1e29f)return;
    raster_tri_shaded(s0,s1,s2,tex);
}

/* =========================================================
 *  Modelo cubo
 * ========================================================= */
static vertex cube_v[24];
static int cube_i[36];
static void build_cube(void){
    cube_v[0] =(vertex){{-0.5f,-0.5f,0.5f},{0,0,1},{0,1}};
    cube_v[1] =(vertex){{ 0.5f,-0.5f,0.5f},{0,0,1},{1,1}};
    cube_v[2] =(vertex){{ 0.5f, 0.5f,0.5f},{0,0,1},{1,0}};
    cube_v[3] =(vertex){{-0.5f, 0.5f,0.5f},{0,0,1},{0,0}};
    cube_v[4] =(vertex){{ 0.5f,-0.5f,-0.5f},{0,0,-1},{0,1}};
    cube_v[5] =(vertex){{-0.5f,-0.5f,-0.5f},{0,0,-1},{1,1}};
    cube_v[6] =(vertex){{-0.5f, 0.5f,-0.5f},{0,0,-1},{1,0}};
    cube_v[7] =(vertex){{ 0.5f, 0.5f,-0.5f},{0,0,-1},{0,0}};
    cube_v[8] =(vertex){{0.5f,-0.5f, 0.5f},{1,0,0},{0,1}};
    cube_v[9] =(vertex){{0.5f,-0.5f,-0.5f},{1,0,0},{1,1}};
    cube_v[10]=(vertex){{0.5f, 0.5f,-0.5f},{1,0,0},{1,0}};
    cube_v[11]=(vertex){{0.5f, 0.5f, 0.5f},{1,0,0},{0,0}};
    cube_v[12]=(vertex){{-0.5f,-0.5f,-0.5f},{-1,0,0},{0,1}};
    cube_v[13]=(vertex){{-0.5f,-0.5f, 0.5f},{-1,0,0},{1,1}};
    cube_v[14]=(vertex){{-0.5f, 0.5f, 0.5f},{-1,0,0},{1,0}};
    cube_v[15]=(vertex){{-0.5f, 0.5f,-0.5f},{-1,0,0},{0,0}};
    cube_v[16]=(vertex){{-0.5f,0.5f, 0.5f},{0,1,0},{0,1}};
    cube_v[17]=(vertex){{ 0.5f,0.5f, 0.5f},{0,1,0},{1,1}};
    cube_v[18]=(vertex){{ 0.5f,0.5f,-0.5f},{0,1,0},{1,0}};
    cube_v[19]=(vertex){{-0.5f,0.5f,-0.5f},{0,1,0},{0,0}};
    cube_v[20]=(vertex){{-0.5f,-0.5f,-0.5f},{0,-1,0},{0,1}};
    cube_v[21]=(vertex){{ 0.5f,-0.5f,-0.5f},{0,-1,0},{1,1}};
    cube_v[22]=(vertex){{ 0.5f,-0.5f, 0.5f},{0,-1,0},{1,0}};
    cube_v[23]=(vertex){{-0.5f,-0.5f, 0.5f},{0,-1,0},{0,0}};
    for(int f=0;f<6;f++){
        cube_i[f*6+0]=f*4+0;
        cube_i[f*6+1]=f*4+1;
        cube_i[f*6+2]=f*4+2;
        cube_i[f*6+3]=f*4+0;
        cube_i[f*6+4]=f*4+2;
        cube_i[f*6+5]=f*4+3;
    }
}

/* =========================================================
 *  Escena + present
 * ========================================================= */
static void present(void){
    if(!g_fb_active)return;
    for(u32 y=0;y<g_fb_h;y++){
        volatile u32* dst=(volatile u32*)(g_fb+y*g_fb_pitch);
        u32* src=g_backbuf+y*FB_W;
        for(u32 x=0;x<g_fb_w;x++)dst[x]=src[x];
    }
}
static void draw_scene(float angle){
    for(int y=0;y<FB_H;y++){
        u32 col=0xFF000000u|((u32)(y*40/FB_H)<<8)|(u32)(y*80/FB_H);
        u32* row=g_backbuf+y*FB_W;
        for(int x=0;x<FB_W;x++)row[x]=col;
    }
    for(int i=0;i<FB_W*FB_H;i++)zbuf[i]=1e30f;

    mat4 proj=m4persp(1.047f,(float)FB_W/(float)FB_H,0.1f,100.0f);
    mat4 view=m4lookAt(v3(0.0f,1.5f,4.0f),v3(0.0f,0.0f,0.0f),v3(0.0f,1.0f,0.0f));
    mat4 vp=m4mul(proj,view);

    mat4 floor_model=m4id();
    mat4 floor_mvp=m4mul(vp,floor_model);
    vertex fl0={(vec3){-2.0f,-1.0f,-2.0f},(vec3){0,1,0},(vec2){0.0f,0.0f}};
    vertex fl1={(vec3){ 2.0f,-1.0f,-2.0f},(vec3){0,1,0},(vec2){4.0f,0.0f}};
    vertex fl2={(vec3){ 2.0f,-1.0f, 2.0f},(vec3){0,1,0},(vec2){4.0f,4.0f}};
    vertex fl3={(vec3){-2.0f,-1.0f, 2.0f},(vec3){0,1,0},(vec2){0.0f,4.0f}};
    render_tri(floor_mvp,floor_model,fl0,fl1,fl2,&tx_checker);
    render_tri(floor_mvp,floor_model,fl0,fl2,fl3,&tx_checker);

    mat4 cube_model=m4mul(m4rotY(angle),m4rotX(angle*0.7f));
    mat4 cube_mvp=m4mul(vp,cube_model);
    for(int f=0;f<6;f++){
        int i0=cube_i[f*6+0],i1=cube_i[f*6+1],i2=cube_i[f*6+2];
        int i3=cube_i[f*6+3],i4=cube_i[f*6+4],i5=cube_i[f*6+5];
        render_tri(cube_mvp,cube_model,cube_v[i0],cube_v[i1],cube_v[i2],&tx_wood);
        render_tri(cube_mvp,cube_model,cube_v[i3],cube_v[i4],cube_v[i5],&tx_wood);
    }
    present();
}
static void cmd_cube(void){
    if(!g_fb_active){print("Sin framebuffer VBE, 3D no disponible.\n");return;}
    if(g_fb_w!=FB_W||g_fb_h!=FB_H){print("Framebuffer != 800x600, 3D no disponible.\n");return;}
    print("Demo 3D: cubo + suelo + Phong. Pulsa tecla para salir.\n");
    for(volatile int i=0;i<3000000;i++);
    kh=kt=0;
    int frame=0;
    while(1){
        draw_scene((float)frame*0.03f);
        frame++;
        if(kh!=kt){kh=kt=0;break;}
        if(frame>3000)break;
    }
    fb_clear(c_bg);
    c_row=c_col=0;
    print("Demo 3D terminado.\n");
}

/* =========================================================
 *  Cargador de modulo multiboot
 * ========================================================= */
static int load_module(u32 ms,u32 me){
    u32 sz=me-ms;
    if(!sz){
        print("[ERROR] Modulo vacio.\n");
        return -1;
    }
    if(sz>USER_CODE_MAX){
        print("[ERROR] Modulo supera los 64KB.\n");
        return -1;
    }
    
    u32 pages=(sz+0xFFFu)>>12;
    g_user_code_pages = 0;
    
    for(u32 i=0;i<pages;i++){
        u32 pc=pmm_alloc();
        if(!pc){
            print("[ERROR] OOM: Sin memoria para el codigo.\n");
            cleanup_userland();
            return -1;
        }
        
        if(map_page(USER_CODE_VADDR+i*0x1000,pc,0x7) != 0){
            print("[ERROR] OOM: Sin memoria para Page Table.\n");
            pmm_free(pc);
            cleanup_userland();
            return -1;
        }
        
        g_user_code_pages++;
    }
    
    u32 ps=pmm_alloc();
    if(!ps){
        print("[ERROR] OOM: Sin memoria para la pila.\n");
        cleanup_userland();
        return -1;
    }
    
    if(map_page(USER_STACK_VADDR,ps,0x7) != 0){
        print("[ERROR] OOM: Sin memoria para mapear pila.\n");
        pmm_free(ps);
        cleanup_userland();
        return -1;
    }

    u8*src=(u8*)ms,*dst=(u8*)USER_CODE_VADDR;
    for(u32 i=0;i<sz;i++)dst[i]=src[i];
    run_user_program(USER_CODE_VADDR,USER_STACK_TOP);
    return 0;
}

/* =========================================================
 *  Comandos
 * ========================================================= */
static void cmd_help(void){
    print("Comandos:\n");
    print(" help clear sysinfo mem echo calc\n");
    print(" edit tictactoe run cube lspci wifi\n");
    print(" diskinfo ifconfig reboot halt\n");
}
static void cmd_lspci(void){
    if(!g_pci_n){print("Sin PCI\n");return;}
    for(int i=0;i<g_pci_n;i++){
        pci_dev*d=&g_pci[i];
        print_hex(d->vendor);putc(':');print_hex(d->device);
        print(" [");print_hex(d->cls);putc(':');print_hex(d->subcls);putc(']');
        print(" bus=");print_int((int)d->bus);putc('\n');
    }
}
static void cmd_diskinfo(void){
    if(g_port<0){print("No SATA\n");return;}
    u8 sec[512];
    if(ahci_read_sector(0,sec)==0){
        print("MBR: ");print_hex2(sec[510]);putc(' ');print_hex2(sec[511]);putc('\n');
    } else print("error de lectura\n");
}
static void cmd_ifconfig(void){
    if(!g_nic_io){print("No NIC\n");return;}
    print("eth0 MAC ");for(int i=0;i<6;i++){print_hex2(g_mac[i]);if(i<5)putc(':');}
    putc('\n');
}
/* Wi-Fi PCI discovery: no radio initialization or association yet. */
static const char *wifi_vendor(u16 vendor){
    switch(vendor){
        case 0x14c3: return "MediaTek";
        case 0x8086: return "Intel";
        case 0x168c: case 0x17cb: return "Qualcomm/Atheros";
        case 0x10ec: return "Realtek";
        case 0x14e4: return "Broadcom";
        default: return "Unknown";
    }
}
static void cmd_wifi(void){
    int found=0;
    for(int i=0;i<g_pci_n;i++){
        pci_dev *d=&g_pci[i];
        if(d->cls!=0x02 || d->subcls!=0x80) continue;
        found++;
        print("Network controller: ");print(wifi_vendor(d->vendor));
        print(" PCI ");print_hex(d->vendor);putc(':');print_hex(d->device);
        if(d->vendor==0x14c3 && (d->device==0x7961 || d->device==0x0608)) print(" MT7921 target");
        print(" - detected only; radio driver unavailable\n");
    }
    if(!found) print("No PCI wireless candidates found.\n");
}

static void cmd_mem(void){
    u32 used=0;
    for(u32 i=0;i<pmm_max_pages;i++)
        if(pmm_bitmap[i/8]&(1<<(i%8)))used++;
    print("Paginas: ");print_int((int)pmm_max_pages);
    print(" usadas: ");print_int((int)used);
    print(" libres: ");print_int((int)(pmm_max_pages-used));putc('\n');
    print("RAM: ");print_int((int)((g_mem_lower+g_mem_upper)/1024));print(" MB\n");
}
static void cmd_calc(const char*args){
    while(*args==' ')args++;
    int a=atoi(args);
    while(*args&&*args!=' ')args++;
    while(*args==' ')args++;
    if(!*args){print("calc A OP B\n");return;}
    char op=*args++;while(*args==' ')args++;
    int b=atoi(args),r=0;
    if(op=='+')r=a+b;else if(op=='-')r=a-b;
    else if(op=='*')r=a*b;
    else if(op=='/'){if(!b){print("div/0\n");return;}r=a/b;}
    else{print("op invalido\n");return;}
    print_int(a);putc(' ');putc(op);putc(' ');print_int(b);
    print(" = ");print_int(r);putc('\n');
}
static char ebuf[2048];static int elen=0;
static void cmd_edit(void){
    print("Editor (:wq guarda, :q sale)\n");
    elen=0;char line[128];
    while(1){
        readline(line,128);
        if(!strcmp(line,":wq"))break;
        if(!strcmp(line,":q")){elen=0;break;}
        int l=strlen(line);
        if(elen+l+1<(int)sizeof(ebuf)){
            for(int i=0;i<l;i++)ebuf[elen++]=line[i];ebuf[elen++]='\n';
        }
    }
    if(elen){
        print("--- guardado ---\n");
        for(int i=0;i<elen;i++)putc(ebuf[i]);
        print("----------------\n");
    }
}
static char bd[9];
static const int wl[8][3]={{0,1,2},{3,4,5},{6,7,8},{0,3,6},{1,4,7},{2,5,8},{0,4,8},{2,4,6}};
static void draw_bd(void){putc('\n');
    for(int i=0;i<3;i++){print("  ");
        for(int j=0;j<3;j++){putc(bd[i*3+j]);if(j<2)print(" | ");}
        putc('\n');if(i<2)print("---+---+---\n");}putc('\n');}
static char winner(void){
    for(int i=0;i<8;i++){char a=bd[wl[i][0]];
        if(a!=' '&&a==bd[wl[i][1]]&&a==bd[wl[i][2]])return a;}return 0;}
static int ai_move(char me,char foe){
    for(int i=0;i<8;i++){int a=wl[i][0],b=wl[i][1],c=wl[i][2];
        char va=bd[a],vb=bd[b],vc=bd[c];
        if(va==me&&vb==me&&vc==' ')return c;
        if(va==me&&vc==me&&vb==' ')return b;
        if(vb==me&&vc==me&&va==' ')return a;}
    for(int i=0;i<8;i++){int a=wl[i][0],b=wl[i][1],c=wl[i][2];
        char va=bd[a],vb=bd[b],vc=bd[c];
        if(va==foe&&vb==foe&&vc==' ')return c;
        if(va==foe&&vc==foe&&vb==' ')return b;
        if(vb==foe&&vc==foe&&va==' ')return a;}
    if(bd[4]==' ')return 4;
    int cs[4]={0,2,6,8};
    for(int i=0;i<4;i++)if(bd[cs[i]]==' ')return cs[i];
    for(int i=0;i<9;i++)if(bd[i]==' ')return i;
    return -1;
}
static void cmd_ttt(void){
    for(int i=0;i<9;i++)bd[i]=' ';
    print("Tres en Raya: 'X'=tu, 'O'=CPU\n");
    char t='X',line[8];
    for(int m=0;m<9;m++){
        draw_bd();
        if(t=='X'){
            print("Tu turno (1-9): ");readline(line,8);
            int p=atoi(line)-1;
            if(p<0||p>8||bd[p]!=' ')print("invalido\n");
            else bd[p]='X';
        }else{print("CPU...\n");int p=ai_move('O','X');if(p>=0)bd[p]='O';}
        char w=winner();
        if(w){draw_bd();print(w=='X'?"Ganaste!\n":"Gano CPU\n");return;}
        t=(t=='X')?'O':'X';
    }
    draw_bd();print("Empate\n");
}
static void cmd_reboot(void){
    while(inb(0x64)&2);outb(0x64,0xFE);
    while(1)__asm__ volatile("hlt");
}

/* =========================================================
 *  Shell
 * ========================================================= */
static void shell(void){
    char line[256];
    __asm__ volatile("mov %%esp,%0\nmov %%ebp,%1":"=m"(g_rec_esp),"=m"(g_rec_ebp));
    g_rec_eip=(u32)&&rec_entry;

rec_entry:
    user_running=0;
    while(1){
        print("trixnux> ");
        readline(line,sizeof(line));
        char*p=line;while(*p==' ')p++;if(!*p)continue;
        char cmd[32];int i=0;
        while(*p&&*p!=' '&&i<31)cmd[i++]=*p++;
        cmd[i]=0;while(*p==' ')p++;char*args=p;

        if     (!strcmp(cmd,"help"))cmd_help();
        else if(!strcmp(cmd,"clear"))clear();
        else if(!strcmp(cmd,"sysinfo")){
            print("Trixnux v0.7.4\n");
            print("Framebuffer: ");print(g_fb_active?"activo":"VGA texto");putc('\n');
            if(g_fb_active){print_int((int)g_fb_w);putc('x');print_int((int)g_fb_h);putc('\n');}
            print("RAM: ");print_int((int)((g_mem_lower+g_mem_upper)/1024));print(" MB\n");
        }
        else if(!strcmp(cmd,"mem"))cmd_mem();
        else if(!strcmp(cmd,"echo")){print(args);putc('\n');}
        else if(!strcmp(cmd,"calc"))cmd_calc(args);
        else if(!strcmp(cmd,"edit"))cmd_edit();
        else if(!strcmp(cmd,"tictactoe"))cmd_ttt();
        else if(!strcmp(cmd,"cube"))cmd_cube();
        else if(!strcmp(cmd,"lspci"))cmd_lspci();
        else if(!strcmp(cmd,"diskinfo"))cmd_diskinfo();
        else if(!strcmp(cmd,"ifconfig"))cmd_ifconfig();
        else if(!strcmp(cmd,"wifi"))cmd_wifi();
        else if(!strcmp(cmd,"run")){
            if(!g_mod_start){print("No modulo\n");continue;}
            print("[kernel] lanzando ring 3...\n");
            load_module(g_mod_start,g_mod_end);
            print("[kernel] de vuelta\n");
        }
        else if(!strcmp(cmd,"reboot"))cmd_reboot();
        else if(!strcmp(cmd,"halt")){
            print("CPU detenida.\n");
            while(1)__asm__ volatile("cli; hlt");
        }
        else{print("'");print(cmd);print("' desconocido. 'help'.\n");}
    }
}

/* =========================================================
 *  MAIN
 * ========================================================= */
void kernel_main(u32 magic,u32 mbi){
    if(magic==0x2BADB002){
        u32*m=(u32*)mbi;
        if(m[0]&1){g_mem_lower=m[1];g_mem_upper=m[2];}
        if(m[0]&(1u<<6)){ // MAPA DE MEMORIA (bit 6)
            g_mmap_length = m[11];
            g_mmap_addr   = m[12];
        }
        if(m[0]&(1u<<3)){
            u32 mc=m[5],ma=m[6];
            if(mc>=1){u32*mod=(u32*)ma;g_mod_start=mod[0];g_mod_end=mod[1];}
        }
    }

    gdt_init();
    idt_init();
    pic_remap();
    paging_init();
    pmm_init(g_mem_lower+g_mem_upper, g_mmap_addr, g_mmap_length, g_mod_start, g_mod_end);
    fb_init(mbi);

    clear();
    print("==========================================\n");
    print("            T R I X N U X  v0.7.4\n");
    print("   IDT + paging + PCI + AHCI + 3D Phong\n");
    print("   Release Candidate\n");
    print("==========================================\n\n");

    g_pci_n=pci_scan(g_pci,64);
    for(int i=0;i<g_pci_n;i++)
        if(g_pci[i].cls==0x01&&g_pci[i].subcls==0x06)
            {ahci_init(&g_pci[i]);break;}
    for(int i=0;i<g_pci_n;i++)
        if(g_pci[i].vendor==0x10EC&&g_pci[i].device==0x8139)
            {rtl8139_init(&g_pci[i]);break;}

    gen_textures();
    build_cube();
    g_light_dir    =v3norm(v3( 0.4f, 0.7f, 0.6f));
    g_light_color  =v3(1.0f,0.95f,0.85f);
    g_ambient_color=v3(0.20f,0.20f,0.28f);
    g_camera_pos   =v3(0.0f,1.5f,4.0f);

    print("[OK] Kernel base inicializado\n");
    print("[OK] Framebuffer: ");
    if(g_fb_active){print_int((int)g_fb_w);putc('x');print_int((int)g_fb_h);print(" 32bpp\n");}
    else print("VGA texto\n");
    print("[OK] 3D: texturas + Phong + z-buffer\n");
    print("[OK] PCI: ");print_int(g_pci_n);print(" dispositivos\n");
    if(g_port >= 0) print("[OK] SATA/AHCI inicializado\n");
    if(g_nic_io)print("[OK] RTL8139 activo\n");
    print("\nEscribe 'help' y luego 'cube'.\n\n");

    __asm__ volatile("sti");
    shell();
}