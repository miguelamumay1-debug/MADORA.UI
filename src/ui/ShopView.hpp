#pragma once
#include "DrawUtils.hpp"
#include "Animations.hpp"
#include "TextureCache.hpp"
#include "../core/InputManager.hpp"
#include <filesystem>
#include <fstream>
#include <sstream>
#include <vector>
#ifdef __linux__
#include <unistd.h>
#include <sys/wait.h>
#endif

namespace madora {
class ShopView {
public:
    struct Port { std::string file, title, detail, availability, instructions, bytes; };
    std::vector<Port> ports;
    std::vector<int> list;
    int selected = 0, tab = 0, pid = -1;
    bool detail = false, confirm = false, busy = false, installing = false;
    float slide = 0, detailTime = 0;
    int updatePid = -1;
    std::string updateName;
    std::string message, root, worker, roms;

    void filter() {
        list.clear();
        for (int i=0;i<(int)ports.size();++i) {
            // Free packages are shown in the free collection.
            if (tab == 2 && ports[i].availability != "free") continue;
            list.push_back(i);
        }
        selected = 0; slide = 0;
    }
    bool updateReady(const std::string& base) const { std::error_code ec; return std::filesystem::is_regular_file(base+"/madora/downloaded-update/madora-ui",ec); }
    bool updateReady() const { return updateReady(roms); }
    void open(const std::string& assets, const std::string& romRoot, bool updates=false) {
        roms=romRoot; root=romRoot+"/madora/shop"; worker=assets+"/madora_shop.py";
        std::error_code ec; std::filesystem::create_directories(root,ec);
        tab=updates?3:0; detail=false; confirm=false; load();
        if(updates) readUpdateName();
        if (ports.empty() && !busy) start(false);
    }
    void readUpdateName() {
        std::ifstream f(roms+"/madora/downloaded-update/release-name.txt");
        if(!std::getline(f,updateName)) updateName.clear();
    }
    void downloadUpdate() {
#ifdef __linux__
        if(updatePid>0) return;
        std::string script=std::filesystem::path(worker).parent_path().string()+"/package_update.sh";
        updatePid=fork();
        if(updatePid==0) { execl("/bin/bash","bash",script.c_str(),roms.c_str(),"download",(char*)nullptr); _exit(127); }
        if(updatePid<0) { updatePid=-1; message="No se pudo iniciar la descarga"; }
        else message="Descargando actualización…";
#else
        message="Disponible en la consola";
#endif
    }
    void load() {
        ports.clear(); std::ifstream in(root+"/catalog.tsv"); std::string line;
        while(std::getline(in,line)) {
            if (!line.empty() && line.back()=='\r') line.pop_back();
            std::vector<std::string> fields; std::stringstream ss(line); std::string f;
            while(std::getline(ss,f,'\t')) fields.push_back(f);
            if(fields.size()>=3) ports.push_back({fields[0],fields[1],fields[2],
                fields.size()>3?fields[3]:"",fields.size()>4?fields[4]:"",fields.size()>5?fields[5]:""});
        }
        filter();
    }
    void start(bool install) {
        if(busy || (install && list.empty())) return;
#ifdef __linux__
        pid=fork();
        if(pid==0) {
            if(install) execlp("python3","python3",worker.c_str(),root.c_str(),"install",ports[list[selected]].file.c_str(),roms.c_str(),(char*)nullptr);
            else execlp("python3","python3",worker.c_str(),root.c_str(),"catalog",(char*)nullptr);
            _exit(127);
        }
        if(pid<0) { message="No se pudo iniciar la operación"; return; }
        busy=true; installing=install; message=install?"Instalando con PortMaster…":"Consultando catálogo…";
#else
        message="La instalación requiere Linux";
#endif
    }
    void poll(float dt) {
        slide+=(std::max(0, (selected-(tab==0?1:0))/3)*1.0f-slide)*(1.0f-std::exp(-18.0f*dt));
        detailTime=std::clamp(detailTime+(detail?dt:-dt)*4.0f,0.0f,1.0f);
#ifdef __linux__
        if(updatePid>0) {
            int st=0; if(waitpid(updatePid,&st,WNOHANG)==updatePid) {
                updatePid=-1; readUpdateName();
                message=WIFEXITED(st)&&WEXITSTATUS(st)==0?"Lista para instalar en Ajustes > Software":"No se pudo descargar la actualización";
            }
        }
        if(!busy || pid<=0) return;
        int status=0;
        if(waitpid(pid,&status,WNOHANG)!=pid) return;
        busy=false; pid=-1;
        std::ifstream in(root+"/status.txt"); std::string state; std::getline(in,state); std::getline(in,message);
        if(!WIFEXITED(status)||WEXITSTATUS(status)!=0) {
            if(state!="error" || message.empty()) message="No se pudo completar la operación";
        }
        if(!installing) load();
#endif
    }
    bool action(NavAction a) {
        if(tab==3) {
            if(a==NavAction::B) return false;
            if(a==NavAction::L1 || a==NavAction::R1) { tab=(tab+(a==NavAction::R1?1:3))%4; filter(); }
            else if(a==NavAction::A || a==NavAction::X) downloadUpdate();
            return true;
        }
        if(confirm) {
            if(a==NavAction::A) {confirm=false; start(true);}
            if(a==NavAction::B) confirm=false;
            return true;
        }
        if(detail) {
            if(a==NavAction::B) detail=false;
            if(a==NavAction::A && !busy) confirm=true;
            return true;
        }
        if(a==NavAction::B) return false;
        if(a==NavAction::X && !busy) start(false);
        if(a==NavAction::L1 || a==NavAction::R1) {
            tab=(tab+(a==NavAction::R1?1:3))%4; filter(); if(tab==3) readUpdateName();
        }
        int n=(int)list.size();
        if(n) {
            if(a==NavAction::Left && !(tab==0 && selected==1)) selected=std::max(0,selected-1);
            if(a==NavAction::Right && !(tab==0 && selected==0)) selected=std::min(n-1,selected+1);
            if(a==NavAction::Up) selected=std::max(0,tab==0 && selected<=3?0:selected-3);
            if(a==NavAction::Down) selected=std::min(n-1,tab==0 && selected==0?1:selected+3);
            if(a==NavAction::A) { detail=true; detailTime=0; }
        }
        return true;
    }
    static SDL_Color colorFor(const std::string& name) {
        unsigned h=2166136261u; for(unsigned char c:name) h=(h^c)*16777619u;
        const SDL_Color colors[]={{91,124,250,255},{31,138,109,255},{123,75,214,255},
                                  {184,106,30,255},{15,90,140,255},{140,47,90,255}};
        return colors[h%6];
    }
    void art(SDL_Renderer* r,TTF_Font* font,const Port& p,int x,int y,int w,int h,int rad,const ThemeColors& th) const {
        SDL_Color c=colorFor(p.title);
        fillRoundedRect(r,x,y,w,h,rad,c,1);
        SDL_Color light{(Uint8)std::min(255,c.r+38),(Uint8)std::min(255,c.g+38),(Uint8)std::min(255,c.b+38),255};
        fillRoundedRect(r,x+w/2,y+4,w/2-4,h-8,std::max(2,rad-4),light,0.30f);
        drawText(r,font,p.title.empty()?"?":p.title.substr(0,1),x+w/2,y+h/2,{255,255,255,235},true,true);
    }
    void render(SDL_Renderer* r,TextureCache& cache,const std::string& assets,TTF_Font* lg,TTF_Font* md,TTF_Font* sm,const ThemeColors& th) const {
        fillRoundedRect(r,0,0,640,480,0,{16,18,23,255},1);
        const SDL_Color text{238,241,251,255}, muted{139,146,167,255}, panel{24,27,35,255}, accent=th.focusBorder;
        drawText(r,lg,"Tienda",24,14,text);
        const char* tabs[]={"Destacados","Ports","Gratis","Updates"};
        const int xs[]={254,354,416,496}, widths[]={96,56,74,110};
        for(int i=0;i<4;++i) {
            fillRoundedRect(r,xs[i],17,widths[i],30,16, i==tab?accent:panel,1);
            drawText(r,sm,tabs[i],xs[i]+widths[i]/2,32,i==tab?SDL_Color{16,18,23,255}:text,true,true);
        }
        if(tab==3) {
            fillRoundedRect(r,24,70,592,300,24,panel,1);
            drawText(r,lg,"Actualizaciones de Madora",44,94,text);
            drawTextWrapped(r,sm,"Descarga la nueva versión aquí. Instálala desde Ajustes > Software.",44,135,540,2,muted);
            drawText(r,md,updateReady()?"Paquete descargado": "Paquete de la última versión",44,206,text);
            if(!updateName.empty()) drawText(r,sm,"Madora "+updateName,44,238,muted);
            fillRoundedRect(r,44,286,270,44,22,accent,1);
            drawText(r,sm,updatePid>0?"Descargando…":updateReady()?"Volver a descargar":"Descargar",179,308,{16,18,23,255},true,true);
        } else if(detail && !list.empty()) {
            const auto& p=ports[list[selected]];
            const int dy=static_cast<int>((1.0f-detailTime)*40);
            art(r,lg,p,30,76+dy,210,210,28,th);
            drawTextWrapped(r,md,p.title,260,78+dy,342,2,text);
            drawTextWrapped(r,sm,"PortMaster · "+p.availability,260,136,340,1,muted);
            drawTextWrapped(r,sm,p.detail,260,160+dy,340,5,text);
            fillRoundedRect(r,260,302+dy,340,40,22,accent,1);
            drawText(r,sm,busy?"Instalando…":"Instalar",430,322+dy,{16,18,23,255},true,true);
            if(!message.empty()) drawTextWrapped(r,sm,message,260,352,340,3,muted);
            if(!p.instructions.empty()) drawTextWrapped(r,sm,p.instructions,30,306,210,5,muted);
            if(confirm) {
                fillRoundedRect(r,80,166,480,140,24,panel,1);
                drawTextWrapped(r,md,"¿Instalar "+p.title+"?",104,188,430,2,text);
                drawText(r,sm,"A Confirmar · B Cancelar",320,274,muted,true,true);
            }
        } else {
            SDL_Rect clip{24,58,592,384}; SDL_RenderSetClipRect(r,&clip);
            int top=64;
            if(tab==0 && !list.empty()) {
                const auto& p=ports[list[0]];
                fillRoundedRect(r,30,top,580,130,24,colorFor(p.title),1);
                drawText(r,sm,"Destacado de PortMaster",50,top+16,text);
                drawTextWrapped(r,lg,p.title,50,top+40,520,1,text);
                drawTextWrapped(r,sm,p.detail,50,top+82,520,2,text);
                if(selected==0) MadoraDesignEngine::drawOutline(r,28,top-2,584,134,26,{255,255,255,255},1);
                top+=142;
            }
            for(int i=(tab==0?1:0);i<(int)list.size();++i) {
                const auto& p=ports[list[i]];
                int cell=i-(tab==0?1:0), row=cell/3, col=cell%3, x=30+col*196, y=top+row*140-(int)(slide*140);
                if(y+128<58 || y>442) continue;
                fillRoundedRect(r,x,y,188,128,20,panel,1);
                art(r,md,p,x+8,y+8,172,76,14,th);
                drawTextWrapped(r,sm,p.title,x+8,y+88,170,1,text);
                drawTextWrapped(r,sm,"Port · "+p.availability,x+8,y+106,170,1,muted);
                if(i==selected) MadoraDesignEngine::drawOutline(r,x-2,y-2,192,132,22,{255,255,255,255},1);
            }
            SDL_RenderSetClipRect(r,nullptr);
            if(list.empty()) drawText(r,sm,busy?"Cargando catálogo…":"X Cargar catálogo",320,230,muted,true,true);
        }
        drawTextWrapped(r,sm,message,24,444,590,1,muted);
        drawTextRight(r,sm,detail?"A Instalar · B Volver":"L1/R1 Categoría · A Ver · X Actualizar · B Volver",616,462,muted);
    }
};
}
