#include "sysscope/dashboard.hpp"
#include <ncurses.h>
#include <algorithm>
#include <chrono>
#include <ctime>
#include <iomanip>
#include <iostream>
#include <csignal>
#include <sstream>

namespace sysscope {

static std::string bytes_string(std::uint64_t bytes) {
    const char* units[]={"B","KiB","MiB","GiB","TiB"}; int i=0;
    double v=static_cast<double>(bytes);
    while (v>=1024.0&&i<4) {v/=1024.0;++i;}
    std::ostringstream out; out<<std::fixed<<std::setprecision(v>=100?0:1)<<v<<" "<<units[i];
    return out.str();
}

static double memory_usage(const MemorySnapshot& m) {
    return m.total_kib ? 100.0*(1.0-static_cast<double>(m.available_kib)/static_cast<double>(m.total_kib)) : 0.0;
}

static int usage_pair(double value) {
    if (value>=85.0) return 4;
    if (value>=65.0) return 3;
    return 2;
}

static void mvprint_fit(int y,int x,int width,const std::string& text) {
    if (y<0||x<0||width<=0) return;
    std::string shown=text.substr(0,static_cast<std::size_t>(std::max(0,width)));
    mvaddnstr(y,x,shown.c_str(),width);
}

static void progress_bar(int y,int x,int width,double value) {
    if (width<4) return;
    value=std::clamp(value,0.0,100.0);
    int inner=width-2;
    int filled=static_cast<int>(value/100.0*inner+0.5);
    mvaddch(y,x,'[');
    attron(COLOR_PAIR(usage_pair(value)));
    for (int i=0;i<inner;++i) mvaddch(y,x+1+i,i<filled?'#':'-');
    attroff(COLOR_PAIR(usage_pair(value)));
    mvaddch(y,x+width-1,']');
}

void print_dashboard(const Snapshot& s,bool clear_screen) {
    if (clear_screen) std::cout << "\033[2J\033[H";
    std::cout << "UNCL3_N3RD\nSYSSCOPE | LINUX SYSTEM MONITOR v1.1.0\n";
    std::cout << "Host: "<<s.system.hostname<<"  Kernel: "<<s.system.kernel<<"  Uptime: "<<static_cast<unsigned long long>(s.system.uptime_seconds)<<" s\n";
    std::cout << "CPU: "<<std::fixed<<std::setprecision(1)<<s.cpu.total_utilization<<"%  "
              <<"Load: "<<std::setprecision(2)<<s.system.load1<<" / "<<s.system.load5<<" / "<<s.system.load15<<"\n";
    std::cout << "Memory: "<<bytes_string(s.memory.used_kib*1024)<<" / "<<bytes_string(s.memory.total_kib*1024)<<" ("<<memory_usage(s.memory)<<"%)\n";
    for (const auto& d:s.disks) {
        double u=d.total_bytes?100.0*d.used_bytes/d.total_bytes:0.0;
        std::cout<<"Disk "<<d.path<<": "<<bytes_string(d.used_bytes)<<" / "<<bytes_string(d.total_bytes)<<" ("<<u<<"%)\n";
    }
    for (const auto& n:s.network) std::cout<<"Net "<<n.name<<": RX "<<bytes_string(static_cast<std::uint64_t>(n.rx_bytes_per_second))<<"/s TX "<<bytes_string(static_cast<std::uint64_t>(n.tx_bytes_per_second))<<"/s\n";
    std::cout<<"Processes:\n";
    for (const auto& p:s.processes) std::cout<<p.pid<<" "<<p.state<<" "<<bytes_string(p.rss_kib*1024)<<" "<<p.name<<"\n";
}

class NcursesSession {
public:
    NcursesSession() {
        initscr(); cbreak(); noecho(); keypad(stdscr,true); curs_set(0);
        timeout(250); start_color(); use_default_colors();
        init_pair(1,COLOR_CYAN,-1); init_pair(2,COLOR_GREEN,-1);
        init_pair(3,COLOR_YELLOW,-1); init_pair(4,COLOR_RED,-1);
        init_pair(5,COLOR_WHITE,COLOR_BLUE); init_pair(6,COLOR_MAGENTA,-1);
    }
    ~NcursesSession() { endwin(); }
};

static void draw_header(const Snapshot& s,int cols) {
    attron(COLOR_PAIR(1)|A_BOLD);
    mvprint_fit(0,1,cols-2,"UNCL3_N3RD");
    attroff(COLOR_PAIR(1)|A_BOLD);
    mvprint_fit(1,1,cols-2,"SYSSCOPE | Linux System Monitor v1.1.0");

    std::time_t now=std::time(nullptr); char datebuf[64]={};
    std::strftime(datebuf,sizeof(datebuf),"%Y-%m-%d %H:%M:%S",std::localtime(&now));
    std::ostringstream host; host<<"Host: "<<s.system.hostname<<"  "<<datebuf;
    mvprint_fit(2,1,cols-2,host.str());

    char uptime[96];
    unsigned long seconds=static_cast<unsigned long>(s.system.uptime_seconds);
    std::snprintf(uptime,sizeof(uptime),"Uptime: %02lu:%02lu:%02lu  Load: %.2f %.2f %.2f",
                  seconds/3600,(seconds/60)%60,seconds%60,
                  s.system.load1,s.system.load5,s.system.load15);
    mvprint_fit(3,1,cols-2,uptime);
    mvhline(4,0,'-',cols);
}

static void draw_box_title(int y,int x,int height,int width,const char* title) {
    if (height<2||width<2) return;
    mvaddch(y,x,ACS_ULCORNER); mvhline(y,x+1,ACS_HLINE,width-2); mvaddch(y,x+width-1,ACS_URCORNER);
    mvvline(y+1,x,ACS_VLINE,height-2); mvvline(y+1,x+width-1,ACS_VLINE,height-2);
    mvaddch(y+height-1,x,ACS_LLCORNER); mvhline(y+height-1,x+1,ACS_HLINE,width-2); mvaddch(y+height-1,x+width-1,ACS_LRCORNER);
    attron(COLOR_PAIR(1)|A_BOLD); mvprint_fit(y,x+2,width-4,std::string(" ")+title+" "); attroff(COLOR_PAIR(1)|A_BOLD);
}

static void draw_cpu(const Snapshot& s,int y,int x,int height,int width) {
    draw_box_title(y,x,height,width,"CPU");
    if (height<4||width<12) return;
    mvprint_fit(y+1,x+2,width-4,"TOTAL");
    progress_bar(y+2,x+2,std::min(width-4,30),s.cpu.total_utilization);
    mvprintw(y+2,x+std::min(width-5,31),"%5.1f%%",s.cpu.total_utilization);
    int row=y+4;
    for (std::size_t i=0;i<s.cpu.cores.size()&&row<y+height-1;++i) {
        double u=i<s.cpu.core_utilizations.size()?s.cpu.core_utilizations[i]:0.0;
        std::string label=s.cpu.cores[i].name;
        mvprint_fit(row,x+2,width-4,label);
        progress_bar(row,x+std::min(8,(width/3)),std::max(8,width-12),u);
        mvprintw(row,std::max(x+1,width-7),"%5.1f%%",u);
        ++row;
    }
}

static void draw_memory(const Snapshot& s,int y,int x,int height,int width) {
    draw_box_title(y,x,height,width,"MEMORY");
    if (height<5||width<12) return;
    double u=memory_usage(s.memory);
    progress_bar(y+1,x+2,width-4,u);
    mvprintw(y+2,x+2,"Used:      %s",bytes_string(s.memory.used_kib*1024).c_str());
    mvprintw(y+3,x+2,"Available: %s",bytes_string(s.memory.available_kib*1024).c_str());
    mvprintw(y+4,x+2,"Total:     %s",bytes_string(s.memory.total_kib*1024).c_str());
}

static void draw_disk_network(const Snapshot& s,int y,int x,int height,int width) {
    draw_box_title(y,x,height,width,"DISK & NETWORK");
    int row=y+1;
    attron(COLOR_PAIR(1)|A_BOLD); mvprint_fit(row,x+2,width-4,"DISKS"); attroff(COLOR_PAIR(1)|A_BOLD); ++row;
    for (const auto& d:s.disks) {
        if (row>=y+height-1) break;
        double u=d.total_bytes?100.0*d.used_bytes/d.total_bytes:0.0;
        mvprint_fit(row,x+2,width-4,d.path+"  "+bytes_string(d.used_bytes)+" / "+bytes_string(d.total_bytes)+"  avail "+bytes_string(d.available_bytes));
        ++row; if (row<y+height-1) progress_bar(row++,x+2,std::min(width-4,42),u);
    }
    if (row<y+height-1) {attron(COLOR_PAIR(1)|A_BOLD); mvprint_fit(++row,x+2,width-4,"NETWORK"); attroff(COLOR_PAIR(1)|A_BOLD); ++row;}
    for (const auto& n:s.network) {
        if (row>=y+height-1) break;
        std::ostringstream text; text<<n.name<<"  DOWN "<<bytes_string(static_cast<std::uint64_t>(n.rx_bytes_per_second))<<"/s  UP "<<bytes_string(static_cast<std::uint64_t>(n.tx_bytes_per_second))<<"/s";
        mvprint_fit(row++,x+2,width-4,text.str());
    }
}

static void draw_processes(const Snapshot& s,int y,int x,int height,int width,int selected,int scroll) {
    draw_box_title(y,x,height,width,"PROCESSES");
    if (height<4||width<20) return;
    mvprint_fit(y+1,x+2,width-4,"  PID   STATE     CPU%         RSS            NAME");
    mvhline(y+2,x+1,ACS_HLINE,width-2);

    int available=height-4;
    for (int i=0;i<available&&i+scroll<static_cast<int>(s.processes.size());++i) {
        const auto& p=s.processes[static_cast<std::size_t>(i+scroll)];
        char row[512];
        std::snprintf(row,sizeof(row),"%6d   %c      %6.1f   %12s  %.70s",p.pid,p.state,p.cpu_percent,
                      bytes_string(p.rss_kib*1024).c_str(),p.name.c_str());
        if (i+scroll==selected) {
            attron(COLOR_PAIR(5)|A_BOLD); mvprint_fit(y+3+i,x+2,width-4,row); attroff(COLOR_PAIR(5)|A_BOLD);
        } else mvprint_fit(y+3+i,x+2,width-4,row);
    }
}

static Snapshot collect_snapshot(Config& config,DataAggregator& aggregator,ProcessMonitor& processes) {
    Snapshot s=aggregator.collect();
    ProcessMonitor::SortBy sort=ProcessMonitor::SortBy::Memory;
    if (config.process_sort=="pid") sort=ProcessMonitor::SortBy::Pid;
    else if (config.process_sort=="cpu") sort=ProcessMonitor::SortBy::Cpu;
    if (auto ps=processes.sample(sort,config.process_limit)) s.processes=*ps;
    return s;
}

static volatile std::sig_atomic_t dashboard_stopping=false;
static void dashboard_signal_handler(int) { dashboard_stopping=true; }

void run_interactive_dashboard(Config& config,DataAggregator& aggregator,ProcessMonitor& processes) {
    NcursesSession session;
    dashboard_stopping=false;
    std::signal(SIGINT,dashboard_signal_handler);
    std::signal(SIGTERM,dashboard_signal_handler);

    int view=0,selected=0,scroll=0;
    Snapshot snapshot=collect_snapshot(config,aggregator,processes);

    for (;;) {
        if (dashboard_stopping) break;
        getmaxyx(stdscr,LINES,COLS);
        timeout(static_cast<int>(std::clamp(config.refresh_interval.count(),100L,60000L)));
        erase();

        int rows,cols; getmaxyx(stdscr,rows,cols);
        if (rows<12||cols<50) {
            mvprint_fit(0,1,cols-2,"UNCL3_N3RD / SYSSCOPE");
            mvprint_fit(2,1,cols-2,"Terminal too small. Resize to at least 50x12.");
            mvprint_fit(rows>3?rows-1:3,1,cols-2,"q Quit  ? Help");
        } else {
            draw_header(snapshot,cols);
            if (view==1) draw_cpu(snapshot,5,0,rows-8,cols);
            else if (view==2) {
                draw_memory(snapshot,5,0,std::max(7,(rows-8)/2),cols);
                draw_disk_network(snapshot,5+(rows-8)/2,0,(rows-8)-(rows-8)/2,cols);
            } else if (view==3) draw_processes(snapshot,5,0,rows-8,cols,selected,scroll);
            else if (view==4) {
                draw_disk_network(snapshot,5,0,std::max(7,(rows-8)/2),cols);
                draw_memory(snapshot,5+(rows-8)/2,0,(rows-8)-(rows-8)/2,cols);
            } else {
                int left=cols*2/3; int right=cols-left;
                int top=(rows-8)*2/3; int bottom=(rows-8)-top;
                draw_cpu(snapshot,5,0,top,left);
                draw_memory(snapshot,5,left,top,right);
                draw_processes(snapshot,5+top,0,bottom,left+right,selected,scroll);
            }
        }

        mvhline(rows-2,0,'-',cols);
        std::string footer="SORT:"+config.process_sort+"  [1]CPU [2]MEM [3]PROC [4]DISK/NET  [m]MEM [c]CPU [p]PID  [r]F5 Refresh  [?]Help [q]Quit";
        mvprint_fit(rows-1,1,cols-2,footer);
        refresh();

        int ch=getch();
        if (ch=='q'||ch=='Q'||ch==27) break;
        if (ch=='r'||ch=='R'||ch==KEY_F(5)) {
            snapshot=collect_snapshot(config,aggregator,processes);
            selected=0;
            scroll=0;
        }
        else if (ch=='1') view=1;
        else if (ch=='2') view=2;
        else if (ch=='3') view=3;
        else if (ch=='4') view=4;
        else if (ch=='0') view=0;
        else if (ch=='m'||ch=='M') {
            config.process_sort="memory";
            snapshot=collect_snapshot(config,aggregator,processes);
            selected=0; scroll=0;
        }
        else if (ch=='c'||ch=='C') {
            config.process_sort="cpu";
            snapshot=collect_snapshot(config,aggregator,processes);
            selected=0; scroll=0;
        }
        else if (ch=='p'||ch=='P') {
            config.process_sort="pid";
            snapshot=collect_snapshot(config,aggregator,processes);
            selected=0; scroll=0;
        }
        else if (ch=='?'||ch=='h') {
            int h=12,w=std::min(cols-4,72),y=std::max(1,(rows-h)/2),x=std::max(1,(cols-w)/2);
            WINDOW* help=newwin(h,w,y,x); box(help,0,0); mvwprintw(help,1,2,"UNCL3_N3RD / SYSSCOPE Help");
            mvwprintw(help,3,2,"q / Esc  Quit"); mvwprintw(help,4,2,"1-4      CPU, Memory, Processes, Disk+Network");
            mvwprintw(help,5,2,"Up/Down  Navigate process rows"); mvwprintw(help,6,2,"m/c/p    Sort memory, CPU, or PID");
            mvwprintw(help,7,2,"r / F5   Refresh samples"); mvwprintw(help,8,2,"CPU process values are calculated from /proc ticks.");
            mvwprintw(help,9,2,"First sample establishes a baseline: 0%% is normal.");
            wrefresh(help); wgetch(help); delwin(help);
        } else if (ch==KEY_UP) selected=std::max(0,selected-1);
        else if (ch==KEY_DOWN) selected=std::min(static_cast<int>(snapshot.processes.size())-1,selected+1);
        else if (ch==KEY_RESIZE) {selected=0;scroll=0;}

        if (ch==ERR||ch==KEY_RESIZE) snapshot=collect_snapshot(config,aggregator,processes);

        int process_rows=std::max(1,rows-13);
        if (selected<scroll) scroll=selected;
        if (selected>=scroll+process_rows) scroll=selected-process_rows+1;
        scroll=std::clamp(scroll,0,std::max(0,static_cast<int>(snapshot.processes.size())-process_rows));
    }
}

} // namespace sysscope
