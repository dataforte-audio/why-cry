// generated from file 'src/whycry.dsp' by dsp2cc:
// Code generated with Faust 2.85.9 (https://faust.grame.fr)


namespace whycry {

class Dsp: public PluginLV2 {
private:
	uint32_t fSampleRate;
	FAUSTFLOAT fHslider0;
	FAUSTFLOAT	*fHslider0_;
	double fRec0[2];
	FAUSTFLOAT fHslider1;
	FAUSTFLOAT	*fHslider1_;
	FAUSTFLOAT fHslider2;
	FAUSTFLOAT	*fHslider2_;
	FAUSTFLOAT fHslider3;
	FAUSTFLOAT	*fHslider3_;
	double fRec7[2];
	FAUSTFLOAT fHslider4;
	FAUSTFLOAT	*fHslider4_;
	FAUSTFLOAT fHslider5;
	FAUSTFLOAT	*fHslider5_;
	double fRec8[2];
	FAUSTFLOAT fHslider6;
	FAUSTFLOAT	*fHslider6_;
	FAUSTFLOAT fHslider7;
	FAUSTFLOAT	*fHslider7_;
	FAUSTFLOAT fHslider8;
	FAUSTFLOAT	*fHslider8_;
	double fRec5[2];
	FAUSTFLOAT fHslider9;
	FAUSTFLOAT	*fHslider9_;
	FAUSTFLOAT fHslider10;
	FAUSTFLOAT	*fHslider10_;
	FAUSTFLOAT fHslider11;
	FAUSTFLOAT	*fHslider11_;
	double fRec3[2];
	FAUSTFLOAT fHslider12;
	FAUSTFLOAT	*fHslider12_;
	FAUSTFLOAT fHslider13;
	FAUSTFLOAT	*fHslider13_;
	FAUSTFLOAT fHslider14;
	FAUSTFLOAT	*fHslider14_;
	double fRec1[2];
	FAUSTFLOAT fHslider15;
	FAUSTFLOAT	*fHslider15_;
	double fRec10[2];

	void connect(uint32_t port,void* data);
	void clear_state_f();
	void init(uint32_t sample_rate);
	void compute(int count, FAUSTFLOAT *input0, FAUSTFLOAT *output0);

	static void clear_state_f_static(PluginLV2*);
	static void init_static(uint32_t sample_rate, PluginLV2*);
	static void compute_static(int count, FAUSTFLOAT *input0, FAUSTFLOAT *output0, PluginLV2*);
	static void del_instance(PluginLV2 *p);
	static void connect_static(uint32_t port,void* data, PluginLV2 *p);
public:
	Dsp();
	~Dsp();
};



Dsp::Dsp()
	: PluginLV2() {
	version = PLUGINLV2_VERSION;
	id = "whycry";
	name = N_("Why Cry?");
	mono_audio = compute_static;
	stereo_audio = 0;
	set_samplerate = init_static;
	activate_plugin = 0;
	connect_ports = connect_static;
	clear_state = clear_state_f_static;
	delete_instance = del_instance;
}

Dsp::~Dsp() {
}

inline void Dsp::clear_state_f()
{
	for (int l0 = 0; l0 < 2; l0 = l0 + 1) fRec0[l0] = 0.0;
	for (int l1 = 0; l1 < 2; l1 = l1 + 1) fRec7[l1] = 0.0;
	for (int l2 = 0; l2 < 2; l2 = l2 + 1) fRec8[l2] = 0.0;
	for (int l3 = 0; l3 < 2; l3 = l3 + 1) fRec5[l3] = 0.0;
	for (int l4 = 0; l4 < 2; l4 = l4 + 1) fRec3[l4] = 0.0;
	for (int l5 = 0; l5 < 2; l5 = l5 + 1) fRec1[l5] = 0.0;
	for (int l6 = 0; l6 < 2; l6 = l6 + 1) fRec10[l6] = 0.0;
}

void Dsp::clear_state_f_static(PluginLV2 *p)
{
	static_cast<Dsp*>(p)->clear_state_f();
}

inline void Dsp::init(uint32_t sample_rate)
{
	fSampleRate = sample_rate;
	clear_state_f();
}

void Dsp::init_static(uint32_t sample_rate, PluginLV2 *p)
{
	static_cast<Dsp*>(p)->init(sample_rate);
}

void always_inline Dsp::compute(int count, FAUSTFLOAT *input0, FAUSTFLOAT *output0)
{
#define fHslider0 (*fHslider0_)
#define fHslider1 (*fHslider1_)
#define fHslider2 (*fHslider2_)
#define fHslider3 (*fHslider3_)
#define fHslider4 (*fHslider4_)
#define fHslider5 (*fHslider5_)
#define fHslider6 (*fHslider6_)
#define fHslider7 (*fHslider7_)
#define fHslider8 (*fHslider8_)
#define fHslider9 (*fHslider9_)
#define fHslider10 (*fHslider10_)
#define fHslider11 (*fHslider11_)
#define fHslider12 (*fHslider12_)
#define fHslider13 (*fHslider13_)
#define fHslider14 (*fHslider14_)
#define fHslider15 (*fHslider15_)
	double fSlow0 = 0.0010000000000000009 * static_cast<double>(fHslider0);
	double fSlow1 = static_cast<double>(fHslider1);
	double fSlow2 = static_cast<double>(fHslider2);
	double fSlow3 = static_cast<double>(fHslider3);
	double fSlow4 = static_cast<double>(fHslider4);
	double fSlow5 = static_cast<double>(fHslider5);
	double fSlow6 = static_cast<double>(fHslider6);
	double fSlow7 = static_cast<double>(fHslider7);
	double fSlow8 = static_cast<double>(fHslider8);
	double fSlow9 = static_cast<double>(fHslider9);
	double fSlow10 = static_cast<double>(fHslider10);
	double fSlow11 = static_cast<double>(fHslider11);
	double fSlow12 = static_cast<double>(fHslider12);
	double fSlow13 = static_cast<double>(fHslider13);
	double fSlow14 = static_cast<double>(fHslider14);
	double fSlow15 = 0.0010000000000000009 * static_cast<double>(fHslider15);
	for (int i0 = 0; i0 < count; i0 = i0 + 1) {
		fRec0[0] = fSlow0 + 0.999 * fRec0[1];
		double fTemp0 = static_cast<double>(input0[i0]);
		double fTemp1 = fSlow1 * fTemp0 + fRec7[1];
		fRec7[0] = fSlow3 * fTemp0 + fRec8[1] - fSlow2 * fTemp1;
		fRec8[0] = fSlow5 * fTemp0 - fSlow4 * fTemp1;
		double fRec9 = fTemp1;
		double fTemp2 = fSlow6 * fRec9 + fRec5[1];
		fRec5[0] = fSlow8 * fRec9 - fSlow7 * fTemp2;
		double fRec6 = fTemp2;
		double fTemp3 = fSlow9 * fRec6 + fRec3[1];
		fRec3[0] = fSlow11 * fRec6 - fSlow10 * fTemp3;
		double fRec4 = fTemp3;
		double fTemp4 = fSlow12 * fRec4 + fRec1[1];
		fRec1[0] = fSlow14 * fRec4 - fSlow13 * fTemp4;
		double fRec2 = fTemp4;
		fRec10[0] = fSlow15 + 0.999 * fRec10[1];
		output0[i0] = static_cast<FAUSTFLOAT>((fTemp0 + 0.1 * fRec10[0] * (fRec2 / std::sqrt(std::sqrt(mydsp_faustpower4_f(0.625 * std::fabs(fRec2)) + 1.0)) - fTemp0)) * std::pow(1e+01, 0.18 * (fRec0[0] + -5.0)));
		fRec0[1] = fRec0[0];
		fRec7[1] = fRec7[0];
		fRec8[1] = fRec8[0];
		fRec5[1] = fRec5[0];
		fRec3[1] = fRec3[0];
		fRec1[1] = fRec1[0];
		fRec10[1] = fRec10[0];
	}
#undef fHslider0
#undef fHslider1
#undef fHslider2
#undef fHslider3
#undef fHslider4
#undef fHslider5
#undef fHslider6
#undef fHslider7
#undef fHslider8
#undef fHslider9
#undef fHslider10
#undef fHslider11
#undef fHslider12
#undef fHslider13
#undef fHslider14
#undef fHslider15
}

void __rt_func Dsp::compute_static(int count, FAUSTFLOAT *input0, FAUSTFLOAT *output0, PluginLV2 *p)
{
	static_cast<Dsp*>(p)->compute(count, input0, output0);
}


void Dsp::connect(uint32_t port,void* data)
{
	switch ((PortIndex)port)
	{
	case C0: 
		fHslider1_ = (float*)data; // , 1.0, -1e+30, 1e+30, 1e-06 
		break;
	case C1: 
		fHslider3_ = (float*)data; // , 0.0, -1e+30, 1e+30, 1e-06 
		break;
	case C10: 
		fHslider10_ = (float*)data; // , 0.0, -1e+30, 1e+30, 1e-06 
		break;
	case C11: 
		fHslider12_ = (float*)data; // , 1.0, -1e+30, 1e+30, 1e-06 
		break;
	case C12: 
		fHslider14_ = (float*)data; // , 0.0, -1e+30, 1e+30, 1e-06 
		break;
	case C13: 
		fHslider13_ = (float*)data; // , 0.0, -1e+30, 1e+30, 1e-06 
		break;
	case C2: 
		fHslider5_ = (float*)data; // , 0.0, -1e+30, 1e+30, 1e-06 
		break;
	case C3: 
		fHslider2_ = (float*)data; // , 0.0, -1e+30, 1e+30, 1e-06 
		break;
	case C4: 
		fHslider4_ = (float*)data; // , 0.0, -1e+30, 1e+30, 1e-06 
		break;
	case C5: 
		fHslider6_ = (float*)data; // , 1.0, -1e+30, 1e+30, 1e-06 
		break;
	case C6: 
		fHslider8_ = (float*)data; // , 0.0, -1e+30, 1e+30, 1e-06 
		break;
	case C7: 
		fHslider7_ = (float*)data; // , 0.0, -1e+30, 1e+30, 1e-06 
		break;
	case C8: 
		fHslider9_ = (float*)data; // , 1.0, -1e+30, 1e+30, 1e-06 
		break;
	case C9: 
		fHslider11_ = (float*)data; // , 0.0, -1e+30, 1e+30, 1e-06 
		break;
	case LEVEL: 
		fHslider0_ = (float*)data; // , 5.0, 0.0, 1e+01, 0.01 
		break;
	case MIX: 
		fHslider15_ = (float*)data; // , 1e+01, 0.0, 1e+01, 0.01 
		break;
	default:
		break;
	}
}

void Dsp::connect_static(uint32_t port,void* data, PluginLV2 *p)
{
	static_cast<Dsp*>(p)->connect(port, data);
}


PluginLV2 *plugin() {
	return new Dsp();
}

void Dsp::del_instance(PluginLV2 *p)
{
	delete static_cast<Dsp*>(p);
}

/*
typedef enum
{
   C0, 
   C1, 
   C10, 
   C11, 
   C12, 
   C13, 
   C2, 
   C3, 
   C4, 
   C5, 
   C6, 
   C7, 
   C8, 
   C9, 
   LEVEL, 
   MIX, 
} PortIndex;
*/

} // end namespace whycry
