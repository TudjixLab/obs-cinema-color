#include <QApplication>
#include <QDialog>
#include <QLabel>
#include <QPixmap>
#include <QVBoxLayout>
#include <QDialogButtonBox>
#include <QIcon>
#include <cmath>
#include <obs-module.h>
#include <graphics/graphics.h>
#include <graphics/vec2.h>
#include <graphics/vec4.h>
#include <array>
#include <string>
#include <mutex>
OBS_DECLARE_MODULE()
OBS_MODULE_USE_DEFAULT_LOCALE("tudjix-cinema-color", "en-US")
struct Param { int stage; const char *name,*label; bool boolean; double def,lo,hi,step; };
static const Param params[]={
#include "params.inc"
};
static const char *names[]={"Group0","Group1","Group2","Group3"};
static std::string key(int i,const char *n){return std::to_string(i)+"_"+n;}
struct Filter {
 obs_source_t *source; std::mutex mutex; obs_data_t *settings=nullptr;
 gs_effect_t *fx[4]{}; gs_texrender_t *capture=nullptr,*out[4]{},*prevIn=nullptr,*prevOut=nullptr;
 uint32_t w=0,h=0; bool valid=false,ready=false;
};
static void defaults(obs_data_t *s){obs_data_set_default_string(s,"preset","custom");obs_data_set_default_bool(s,"advanced_mode",false);obs_data_set_default_bool(s,"bypass",false);for(int i=0;i<4;i++)obs_data_set_default_bool(s,key(i,"enabled").c_str(),true);for(auto &p:params){auto k=key(p.stage,p.name);if(p.boolean)obs_data_set_default_bool(s,k.c_str(),p.def!=0);else obs_data_set_default_double(s,k.c_str(),p.def);}}
static void update(void *d,obs_data_t *s){auto *f=(Filter*)d;std::lock_guard lock(f->mutex);obs_data_addref(s);if(f->settings)obs_data_release(f->settings);f->settings=s;f->valid=false;}
static void destroy(void *d){auto *f=(Filter*)d;obs_enter_graphics();for(auto *e:f->fx)if(e)gs_effect_destroy(e);for(auto *t:f->out)if(t)gs_texrender_destroy(t);for(auto *t:{f->capture,f->prevIn,f->prevOut})if(t)gs_texrender_destroy(t);obs_leave_graphics();if(f->settings)obs_data_release(f->settings);delete f;}
static void *create(obs_data_t *s,obs_source_t *source){auto *f=new Filter;f->source=source;update(f,s);obs_enter_graphics();f->ready=true;for(int i=0;i<4;i++){auto path=std::string("effects/")+std::to_string(i)+".effect";char *file=obs_module_file(path.c_str());char *err=nullptr;f->fx[i]=file?gs_effect_create_from_file(file,&err):nullptr;if(!f->fx[i]){blog(LOG_ERROR,"[Cinema Color] effect %d: %s",i,err?err:"missing");}bfree(err);bfree(file);f->out[i]=gs_texrender_create(GS_RGBA,GS_ZS_NONE);}f->capture=gs_texrender_create(GS_RGBA,GS_ZS_NONE);f->prevIn=gs_texrender_create(GS_RGBA,GS_ZS_NONE);f->prevOut=gs_texrender_create(GS_RGBA,GS_ZS_NONE);obs_leave_graphics();return f;}
static bool begin(gs_texrender_t *t,uint32_t w,uint32_t h){gs_texrender_reset(t);if(!gs_texrender_begin(t,w,h))return false;gs_ortho(0,(float)w,0,(float)h,-100,100);return true;}
static void draw(gs_effect_t *e,gs_texture_t *tex,uint32_t w,uint32_t h){gs_effect_set_texture(gs_effect_get_param_by_name(e,"image"),tex);while(gs_effect_loop(e,"Draw"))gs_draw_sprite(tex,0,w,h);}
static bool copy(gs_texrender_t *t,gs_texture_t *tex,uint32_t w,uint32_t h){if(!t||!tex||!begin(t,w,h))return false;draw(obs_get_base_effect(OBS_EFFECT_DEFAULT),tex,w,h);gs_texrender_end(t);return true;}
static void render(void *d,gs_effect_t *){auto *f=(Filter*)d;std::lock_guard lock(f->mutex);auto *target=obs_filter_get_target(f->source);if(!target||!f->ready||obs_data_get_bool(f->settings,"bypass")){f->valid=false;obs_source_skip_video_filter(f->source);return;}auto w=obs_source_get_base_width(target),h=obs_source_get_base_height(target);if(!w||!h){obs_source_skip_video_filter(f->source);return;}if(w!=f->w||h!=f->h){f->valid=false;f->w=w;f->h=h;}
 bool active = false;

for (int i = 0; i < 4; ++i) {
    if (f->fx[i] && f->out[i] &&
        obs_data_get_bool(
            f->settings, key(i, "enabled").c_str())) {
        active = true;
        break;
    }
}

if (!active || !f->capture) {
    f->valid = false;
    obs_source_skip_video_filter(f->source);
    return;
}
gs_blend_state_push();gs_blend_function(GS_BLEND_ONE,GS_BLEND_ZERO);
 if(!begin(f->capture,w,h)){gs_blend_state_pop();obs_source_skip_video_filter(f->source);return;}
 struct vec4 clear;vec4_zero(&clear);gs_clear(GS_CLEAR_COLOR,&clear,0,0);obs_source_video_render(target);gs_texrender_end(f->capture);
 auto *input=gs_texrender_get_texture(f->capture);if(!input){f->valid=false;gs_blend_state_pop();obs_source_skip_video_filter(f->source);return;}auto *tex=input;
 for(int i=0;i<4;i++){if(!f->fx[i]||!f->out[i]||(i==0&&(!f->prevIn||!f->prevOut))||!obs_data_get_bool(f->settings,key(i,"enabled").c_str())){if(i==0)f->valid=false;continue;}auto *e=f->fx[i];for(auto &p:params)if(p.stage==i){auto *ep=gs_effect_get_param_by_name(e,p.name);if(!ep)continue;auto k=key(i,p.name);if(p.boolean)gs_effect_set_bool(ep,obs_data_get_bool(f->settings,k.c_str()));else gs_effect_set_float(ep,(float)obs_data_get_double(f->settings,k.c_str()));}
 struct vec2 pixel;vec2_set(&pixel,1.f/w,1.f/h);if(auto *p=gs_effect_get_param_by_name(e,"uv_pixel_interval"))gs_effect_set_vec2(p,&pixel);
 if(i==0){gs_effect_set_texture(gs_effect_get_param_by_name(e,"previous_image"),f->valid?gs_texrender_get_texture(f->prevIn):input);gs_effect_set_texture(gs_effect_get_param_by_name(e,"previous_output"),f->valid?gs_texrender_get_texture(f->prevOut):input);gs_effect_set_float(gs_effect_get_param_by_name(e,"elapsed_time_start"),f->valid?1.f:0.f);}
 if(!begin(f->out[i],w,h)){f->valid=false;break;}draw(e,tex,w,h);gs_texrender_end(f->out[i]);tex=gs_texrender_get_texture(f->out[i]);if(i==0){bool a=copy(f->prevIn,input,w,h);bool b=copy(f->prevOut,tex,w,h);f->valid=a&&b&&!obs_data_get_bool(f->settings,key(0,"ShowPreviousFrame").c_str());}}
 gs_blend_state_pop();draw(obs_get_base_effect(OBS_EFFECT_DEFAULT),tex,w,h);
}
static int parameter_group(const Param &p)
{
    if (p.stage == 0) return 0;
    if (p.stage == 1) return 1;
    if (p.stage == 3) return 9;

    std::string n = p.name;

    if (n.rfind("Skin", 0) == 0 || n == "ShowSkinMask")
        return 3;

    if (n.rfind("Focus", 0) == 0 ||
        n == "BackgroundBlur" || n == "ShowFocusMask")
        return 8;

    if (n == "Highlights" || n == "Shadows" ||
        n == "Whites" || n == "Blacks" ||
        n == "HighlightRolloff" ||
        n.rfind("Shadow", 0) == 0 ||
        n == "BlackNeutralization")
        return 4;

    if (n == "CinemaIntensity" ||
        n == "CoolShadows" || n == "WarmHighlights")
        return 5;

    if (n.ends_with("Hue") ||
        n.ends_with("Lightness") ||
        (n.ends_with("Saturation") && n != "Saturation"))
        return 6;

    if (n == "NoiseReduction" ||
        n == "ChromaNoiseReduction" ||
        n == "Sharpness" || n == "DetailRadius")
        return 7;

    return 2;
}

static bool basic_parameter(const Param &p)
{
    const std::string n = p.name;

    if (p.stage == 0)
        return n == "MasterStrength" ||
               n == "HistoryLuma" || n == "HistoryChroma";

    if (p.stage == 1)
        return n == "LumaNR" || n == "ChromaNR" ||
               n == "MasterStrength";

    if (p.stage == 3)
        return n == "BlurStrength";

    return n == "Exposure" ||
           n == "Brightness" ||
           n == "Contrast" ||
           n == "Gamma" ||
           n == "Temperature" ||
           n == "Tint" ||
           n == "Saturation" ||
           n == "Vibrance" ||
           n == "SkinEnabled" ||
           n == "SkinIntensity" ||
           n == "SkinSmooth" ||
           n == "SkinRedness" ||
           n == "SkinYellowness" ||
           n == "Highlights" ||
           n == "Shadows" ||
           n == "CinemaIntensity" ||
           n == "Sharpness" ||
           n == "FocusEnabled" ||
           n == "BackgroundBlur" ||
           n == "MasterIntensity";
}

static bool interface_changed(
    obs_properties_t *root,
    obs_property_t *,
    obs_data_t *settings)
{
    bool advanced = obs_data_get_bool(settings, "advanced_mode");

    for (const auto &p : params) {
        auto k = key(p.stage, p.name);
        auto *prop = obs_properties_get(root, k.c_str());

        if (prop)
            obs_property_set_visible(
                prop, advanced || basic_parameter(p));
    }

    auto *hsl = obs_properties_get(root, "section_6");
    if (hsl)
        obs_property_set_visible(hsl, advanced);

    return true;
}

static bool reset_section(
    obs_properties_t *,
    obs_property_t *property,
    void *data)
{
    auto *f = static_cast<Filter *>(data);
    if (!f)
        return false;

    std::string name = obs_property_name(property);
    int section = std::stoi(
        name.substr(std::string("reset_section_").size()));

    obs_data_t *settings = obs_source_get_settings(f->source);

    for (const auto &p : params) {
        if (parameter_group(p) != section)
            continue;

        auto k = key(p.stage, p.name);

        if (p.boolean)
            obs_data_set_bool(settings, k.c_str(), p.def != 0);
        else
            obs_data_set_double(settings, k.c_str(), p.def);
    }

    obs_source_update(f->source, settings);
    obs_data_release(settings);

    return true;
}
static bool apply_local_profile(
    obs_data_t *settings, const char *filename)
{
    char *path = obs_module_config_path(filename);

    if (!path)
        return false;

    auto *profile = obs_data_create_from_json_file(path);
    bfree(path);

    if (!profile)
        return false;

    if (std::string(obs_data_get_string(profile, "format"))
            != "tudjix-cinema-color" ||
        obs_data_get_int(profile, "schema_version") != 1) {
        obs_data_release(profile);
        return false;
    }

    for (int i = 0; i < 4; ++i) {
        auto k = key(i, "enabled");

        if (obs_data_has_user_value(profile, k.c_str()))
            obs_data_set_bool(settings, k.c_str(),
                obs_data_get_bool(profile, k.c_str()));
    }

    for (const auto &p : params) {
        auto k = key(p.stage, p.name);

        if (!obs_data_has_user_value(profile, k.c_str()))
            continue;

        if (p.boolean) {
            obs_data_set_bool(settings, k.c_str(),
                obs_data_get_bool(profile, k.c_str()));
        } else {
            double v = obs_data_get_double(profile, k.c_str());

            if (!std::isfinite(v)) continue;
            if (v < p.lo) v = p.lo;
            if (v > p.hi) v = p.hi;

            obs_data_set_double(settings, k.c_str(), v);
        }
    }

    obs_data_set_bool(settings, "bypass", false);
    obs_data_release(profile);

    return true;
}
static bool apply_preset(
    obs_properties_t *,
    obs_property_t *,
    void *data)
{
    auto *f = static_cast<Filter *>(data);
    if (!f)
        return false;

    auto *s = obs_source_get_settings(f->source);
    std::string profile = obs_data_get_string(s, "preset");

    if (profile == "custom" || profile.empty()) {
        obs_data_release(s);
        return false;
    }

    if (profile == "ulitbl4" || profile == "legacy") {
        bool ok = apply_local_profile(
            s, profile == "ulitbl4"
                ? "profiles/Ulitbl4.json"
                : "profiles/LegacyCamera.json");

        if (ok)
            obs_source_update(f->source, s);
        else
            blog(LOG_WARNING, "[Cinema Color] Local profile unavailable");

        obs_data_release(s);
        return ok;
    }

auto set = [&](int stage, const char *name, double value) {
        obs_data_set_double(s, key(stage, name).c_str(), value);
    };

    auto flag = [&](int stage, const char *name, bool value) {
        obs_data_set_bool(s, key(stage, name).c_str(), value);
    };

    for (const auto &p : params) {
        if (p.boolean)
            flag(p.stage, p.name, p.def != 0);
        else
            set(p.stage, p.name, p.def);
    }

    for (int i = 0; i < 4; ++i)
        flag(i, "enabled", true);

    obs_data_set_bool(s, "bypass", false);

    // Neutral baseline for built-in presets.
    set(2, "MagentaLightness", 0);
    set(2, "FocusVignette", 0);
    set(3, "BlurStrength", 0);
    flag(2, "FocusEnabled", false);
    flag(3, "enabled", false);

    if (profile == "natural") {
        set(0, "MasterStrength", 45);
        set(1, "MasterStrength", 40);
        set(2, "Contrast", 1.02);
        set(2, "Vibrance", 0.05);
    }
    else if (profile == "cinema") {
        set(2, "Contrast", 1.12);
        set(2, "Saturation", 0.92);
        set(2, "CinemaIntensity", 0.45);
        set(2, "CoolShadows", 0.20);
        set(2, "WarmHighlights", 0.18);
        set(2, "HighlightRolloff", 0.25);
        set(2, "SkinSmooth", 0.08);
    }
    else if (profile == "streamer") {
        set(0, "MasterStrength", 65);
        set(1, "MasterStrength", 55);
        set(2, "Contrast", 1.08);
        set(2, "Vibrance", 0.12);
        set(2, "Sharpness", 0.10);
        set(2, "SkinSmooth", 0.08);
    }
    else if (profile == "lowlight") {
        set(0, "HistoryLuma", 85);
        set(0, "HistoryChroma", 93);
        set(1, "LumaNR", 90);
        set(1, "ChromaNR", 95);
        set(2, "Exposure", 0.20);
        set(2, "Shadows", 0.08);
        set(2, "Sharpness", 0);
    }
    else if (profile == "neon") {
        set(2, "Contrast", 1.10);
        set(2, "Saturation", 1.08);
        set(2, "Vibrance", 0.15);
        set(2, "HighlightRolloff", 0.35);
        set(2, "SkinRedness", 0.12);
        set(2, "SkinSaturation", 0.92);
    }
    else if (profile == "clean") {
        set(0, "MasterStrength", 60);
        set(1, "MasterStrength", 55);
        set(2, "Sharpness", 0.08);
        set(2, "SkinSmooth", 0.05);
    }
    else if (profile == "portrait") {
        set(2, "SkinSmooth", 0.15);
        set(2, "SkinEvenTone", 0.12);
        set(2, "SkinTexture", 0.90);
        set(2, "Contrast", 0.98);
        flag(3, "enabled", true);
        set(3, "BlurStrength", 5);
    }
    else if (profile == "performance") {
        flag(0, "enabled", false);
        flag(1, "enabled", false);
        flag(3, "enabled", false);
        flag(2, "SkinEnabled", false);
        set(2, "NoiseReduction", 0);
        set(2, "ChromaNoiseReduction", 0);
        set(2, "Sharpness", 0);
        set(2, "ShadowChromaReduction", 0);
        set(2, "ShadowProtection", 0);
        set(2, "BlackNeutralization", 0);
    }

    obs_source_update(f->source, s);
    obs_data_release(s);
    return true;
}
static bool save_profile(
    obs_properties_t *,
    obs_property_t *,
    void *data)
{
    auto *f = static_cast<Filter *>(data);
    if (!f)
        return false;

    auto *s = obs_source_get_settings(f->source);
    std::string path = obs_data_get_string(s, "profile_path");

    if (path.empty()) {
        blog(LOG_WARNING, "[Cinema Color] Select a profile file");
        obs_data_release(s);
        return false;
    }

    auto *profile = obs_data_create();

    obs_data_set_int(profile, "schema_version", 1);
    obs_data_set_string(profile, "format", "tudjix-cinema-color");

    for (int i = 0; i < 4; ++i) {
        auto k = key(i, "enabled");
        obs_data_set_bool(
            profile, k.c_str(),
            obs_data_get_bool(s, k.c_str()));
    }

    for (const auto &p : params) {
        auto k = key(p.stage, p.name);

        if (p.boolean) {
            obs_data_set_bool(
                profile, k.c_str(),
                obs_data_get_bool(s, k.c_str()));
        } else {
            obs_data_set_double(
                profile, k.c_str(),
                obs_data_get_double(s, k.c_str()));
        }
    }

    bool ok = obs_data_save_json_safe(
        profile, path.c_str(), "tmp", "bak");

    blog(ok ? LOG_INFO : LOG_ERROR,
         "[Cinema Color] Profile save: %s",
         ok ? "OK" : "FAILED");

    obs_data_release(profile);
    obs_data_release(s);

    return false;
}

static bool load_profile(
    obs_properties_t *,
    obs_property_t *,
    void *data)
{
    auto *f = static_cast<Filter *>(data);
    if (!f)
        return false;

    auto *s = obs_source_get_settings(f->source);
    std::string path = obs_data_get_string(s, "profile_path");

    if (path.empty()) {
        obs_data_release(s);
        return false;
    }

    auto *profile = obs_data_create_from_json_file(path.c_str());

    if (!profile) {
        blog(LOG_ERROR, "[Cinema Color] Invalid profile file");
        obs_data_release(s);
        return false;
    }

    if (std::string(obs_data_get_string(profile, "format"))
            != "tudjix-cinema-color" ||
        obs_data_get_int(profile, "schema_version") != 1) {

        blog(LOG_ERROR, "[Cinema Color] Unsupported profile format");
        obs_data_release(profile);
        obs_data_release(s);
        return false;
    }

    for (int i = 0; i < 4; ++i) {
        auto k = key(i, "enabled");

        if (obs_data_has_user_value(profile, k.c_str()))
            obs_data_set_bool(
                s, k.c_str(),
                obs_data_get_bool(profile, k.c_str()));
    }

    for (const auto &p : params) {
        auto k = key(p.stage, p.name);

        if (!obs_data_has_user_value(profile, k.c_str()))
            continue;

        if (p.boolean) {
            obs_data_set_bool(
                s, k.c_str(),
                obs_data_get_bool(profile, k.c_str()));
        } else {
            double v = obs_data_get_double(profile, k.c_str());

            if (v < p.lo) v = p.lo;
            if (v > p.hi) v = p.hi;

            obs_data_set_double(s, k.c_str(), v);
        }
    }

    obs_data_set_bool(s, "0_ResetHistory", false);
    obs_data_set_bool(s, "0_ShowPreviousFrame", false);
    obs_data_set_bool(s, "1_ShowDifference", false);
    obs_data_set_bool(s, "2_ShowSkinMask", false);
    obs_data_set_bool(s, "2_ShowFocusMask", false);
    obs_data_set_bool(s, "3_ShowFocusMask", false);
    obs_data_set_bool(s, "bypass", false);
    obs_data_set_string(s, "preset", "custom");

    obs_source_update(f->source, s);

    blog(LOG_INFO, "[Cinema Color] Profile loaded");

    obs_data_release(profile);
    obs_data_release(s);

    return true;
}
static std::string diagnostics_text(Filter *f)
{
    if (!f)
        return obs_module_text("Diagnostic.Unavailable");

    std::lock_guard lock(f->mutex);

    std::string result;

    for (int i = 0; i < 4; ++i) {
        result += obs_module_text(names[i]);
        result += ": ";

        if (!f->fx[i] || !f->out[i] || (i == 0 && (!f->prevIn || !f->prevOut)))
            result += obs_module_text("Diagnostic.Error");
        else if (!f->settings ||
                 !obs_data_get_bool(
                     f->settings, key(i, "enabled").c_str()))
            result += obs_module_text("Diagnostic.Disabled");
        else
            result += obs_module_text("Diagnostic.Ready");

        result += "\n";
    }

    result += "\n";
    result += obs_module_text("Diagnostic.Resolution");
    result += ": ";
    result += std::to_string(f->w);
    result += " x ";
    result += std::to_string(f->h);

    result += "\n";
    result += obs_module_text("Diagnostic.History");
    result += ": ";
    result += obs_module_text(
        f->valid ? "Diagnostic.Ready" : "Diagnostic.Empty");

    return result;
}

static bool refresh_diagnostics(
    obs_properties_t *root,
    obs_property_t *,
    void *data)
{
    auto *f = static_cast<Filter *>(data);
    auto *p = obs_properties_get(root, "diagnostic_status");

    if (!p)
        return false;

    auto status = diagnostics_text(f);

    obs_property_set_description(p, status.c_str());

    return true;
}
static bool show_about(
    obs_properties_t *,
    obs_property_t *,
    void *)
{
    QDialog dialog(QApplication::activeWindow());

    dialog.setWindowTitle("Tudjix Lab Cinema Color");

    auto *layout = new QVBoxLayout(&dialog);
    auto *logo = new QLabel(&dialog);

    char *path = obs_module_file(
        "assets/TudjixLab-CinemaColor.png");

    if (path) {
        auto filename = QString::fromUtf8(path);
        QPixmap pixmap(filename);

        if (!pixmap.isNull()) {
            logo->setPixmap(pixmap.scaled(
                128, 128,
                Qt::KeepAspectRatio,
                Qt::SmoothTransformation));

            dialog.setWindowIcon(QIcon(pixmap));
        }

        bfree(path);
    }

    logo->setAlignment(Qt::AlignCenter);
    layout->addWidget(logo);

    auto *title = new QLabel(
        "<h2>Tudjix Lab Cinema Color</h2>", &dialog);

    title->setAlignment(Qt::AlignCenter);
    layout->addWidget(title);


    auto *description = new QLabel(
        QString::fromUtf8(obs_module_text("About.Description")),
        &dialog);

    description->setAlignment(Qt::AlignCenter);
    description->setWordWrap(true);
    layout->addWidget(description);

    auto *website = new QLabel(
        "<a href='https://github.com/TudjixLab/obs-cinema-color'>"
        "GitHub - Tudjix Lab</a>", &dialog);

    website->setAlignment(Qt::AlignCenter);
    website->setOpenExternalLinks(true);
    layout->addWidget(website);

    auto *buttons = new QDialogButtonBox(
        QDialogButtonBox::Close, &dialog);

    QObject::connect(
        buttons, &QDialogButtonBox::rejected,
        &dialog, &QDialog::reject);

    layout->addWidget(buttons);

    dialog.setMinimumWidth(360);
    dialog.exec();

    return false;
}
static obs_properties_t *properties(void *data)
{
    static const char *sections[] = {
        "Section.Temporal",
        "Section.Spatial",
        "Section.Color",
        "Section.Skin",
        "Section.Light",
        "Section.Cinema",
        "Section.HSL",
        "Section.Detail",
        "Section.Focus",
        "Section.SoftFocus"
    };

    auto *root = obs_properties_create();
    obs_properties_add_button(
        root, "about_cinema_color",
        obs_module_text("About.Title"),
        show_about);

    auto *preset = obs_properties_add_list(
        root, "preset", obs_module_text("Preset"),
        OBS_COMBO_TYPE_LIST, OBS_COMBO_FORMAT_STRING);

    static const char *preset_ids[] = {
        "custom", "natural", "cinema", "streamer",
        "lowlight", "neon", "clean", "portrait",
        "performance"
    };

    for (auto *id : preset_ids) {
        auto label = std::string("Preset.") + id;

        obs_property_list_add_string(
            preset, obs_module_text(label.c_str()), id);
    }

        for (auto *id : {"ulitbl4", "legacy"}) {
        const char *filename =
            std::string(id) == "ulitbl4"
                ? "profiles/Ulitbl4.json"
                : "profiles/LegacyCamera.json";

        char *path = obs_module_config_path(filename);
        auto *profile = path
            ? obs_data_create_from_json_file(path)
            : nullptr;

        if (profile) {
            auto label = std::string("Preset.") + id;

            obs_property_list_add_string(
                preset, obs_module_text(label.c_str()), id);

            obs_data_release(profile);
        }

        bfree(path);
    }

obs_properties_add_button(
        root, "apply_preset",
        obs_module_text("ApplyPreset"),
        apply_preset);


        auto *profile_group = obs_properties_create();

    obs_properties_add_path(
        profile_group,
        "profile_path",
        obs_module_text("ProfilePath"),
        OBS_PATH_FILE_SAVE,
        "Cinema Color (*.json)",
        nullptr);

    obs_properties_add_button(
        profile_group,
        "save_profile",
        obs_module_text("SaveProfile"),
        save_profile);

    obs_properties_add_button(
        profile_group,
        "load_profile",
        obs_module_text("LoadProfile"),
        load_profile);

    obs_properties_add_group(
        root,
        "profile_management",
        obs_module_text("ProfileManagement"),
        OBS_GROUP_NORMAL,
        profile_group);

auto *mode = obs_properties_add_bool(
        root, "advanced_mode",
        obs_module_text("AdvancedMode"));

    obs_property_set_modified_callback(
        mode, interface_changed);

    obs_properties_add_bool(
        root, "bypass",
        obs_module_text("OriginalImage"));

    for (int i = 0; i < 10; ++i) {
        auto *group = obs_properties_create();

        int stage = -1;

        if (i == 0) stage = 0;
        if (i == 1) stage = 1;
        if (i == 2) stage = 2;
        if (i == 9) stage = 3;

        if (stage >= 0) {
            obs_properties_add_bool(
                group,
                key(stage, "enabled").c_str(),
                obs_module_text("Enabled"));
        }

        for (const auto &p : params) {
            if (parameter_group(p) != i)
                continue;

            auto k = key(p.stage, p.name);
            auto label = obs_module_text(
                ("Param." + k).c_str());

            if (p.boolean) {
                obs_properties_add_bool(
                    group, k.c_str(), label);
            } else {
                obs_properties_add_float_slider(
                    group, k.c_str(), label,
                    p.lo, p.hi, p.step);
            }
        }

                auto reset_key = "reset_section_" + std::to_string(i);

        obs_properties_add_button(
            group,
            reset_key.c_str(),
            obs_module_text("ResetSection"),
            reset_section);
auto group_key = "section_" + std::to_string(i);

        obs_properties_add_group(
            root,
            group_key.c_str(),
            obs_module_text(sections[i]),
            OBS_GROUP_NORMAL,
            group);
    }

    auto *diagnostic_group = obs_properties_create();

    auto status = diagnostics_text(
        static_cast<Filter *>(data));

    obs_properties_add_text(
        diagnostic_group,
        "diagnostic_status",
        status.c_str(),
        OBS_TEXT_INFO);

    obs_properties_add_button(
        diagnostic_group,
        "refresh_diagnostics",
        obs_module_text("Diagnostic.Refresh"),
        refresh_diagnostics);

    obs_properties_add_group(
        root,
        "diagnostics",
        obs_module_text("Diagnostic.Title"),
        OBS_GROUP_NORMAL,
        diagnostic_group);
    return root;
}
static const char *name(void *){return obs_module_text("FilterName");}
bool obs_module_load(void){obs_source_info info{};info.id="tudjix_lab_cinema_color";info.type=OBS_SOURCE_TYPE_FILTER;info.output_flags=OBS_SOURCE_VIDEO;info.get_name=name;info.create=create;info.destroy=destroy;info.update=update;info.get_defaults=defaults;info.get_properties=properties;info.video_render=render;obs_register_source(&info);return true;}
