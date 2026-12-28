#ifndef _SETTINGS_HPP_
#define _SETTINGS_HPP_

#include "Tool.hpp"

#define SETTINGS_FILENAME "EasyCncCAM_settings.json"

class Settings {
private:
	static Settings settings;
public:
	enum FileNameStyle { Detailed, Compact, Short83 };

	static bool isFileNamePart(const String& part, int maxLength) {
		if (part.IsEmpty() || part.GetCount() > maxLength) return false;
		for (char c : part) {
			if (!IsDigit(c) && !(c >= 'A' && c <= 'Z') && !(c >= 'a' && c <= 'z')) return false;
		}
		return true;
	}

	static bool isValidFileExt() {
		return fileNameStyle != Short83 || isFileNamePart(fileExt, 3);
	}

	static String exportExtension() {
		return fileNameStyle == Detailed ? fileExt : ToUpper(fileExt);
	}

	void Jsonize(JsonIO& jio) {
		if (jio.IsStoring()) {
			JsonIO viewer;
			double arrowAngleGrad = measurersArrowAngle * 360. / M_PI;
			String colorBG = ColorToHtml(viewerBG);
			String colorD = ColorToHtml(drillColor);
			String colorT = ColorToHtml(threadColor);
			String colorM = ColorToHtml(measurersColor);
			viewer
				("background", colorBG)
				("drillColor", colorD)
				("drillLineWidth", drillLineWidth)
				("threadColor", colorT)
				("threadLineWidth", threadLineWidth)
				("measurersColor", colorM)
				("measurersFont", measurersFont)
				("measurersLineWidth", measurersLineWidth)
				("measurersArrowSize", measurersArrowSize)
				("measurersArrowAngle", arrowAngleGrad);
			int style = fileNameStyle;
			jio("tools", tools)("fileExt", fileExt)("fileNameStyle", style);
			jio.Set("viewer", viewer.GetResult());
		} else {
			Value v, j = jio.Get();
			if (!j.IsNull()) {
				tools.Clear();
				jio("tools", tools);
				Value viewer = j["viewer"];
				if (!viewer.IsNull()) {
					if (!(v = viewer["background"]).IsNull()) {
						viewerBG = ColorFromText((String)v);
					}
					if (!(v = viewer["drillColor"]).IsNull()) {
						drillColor = ColorFromText((String)v);
					}
					if (!(v = viewer["drillLineWidth"]).IsNull()) {
						drillLineWidth = v;
					}
					if (!(v = viewer["threadColor"]).IsNull()) {
						threadColor = ColorFromText((String)v);
					}
					if (!(v = viewer["threadLineWidth"]).IsNull()) {
						threadLineWidth = v;
					}
					if (!(v = viewer["measurersColor"]).IsNull()) {
						measurersColor = ColorFromText((String)v);
					}
					if (!(v = viewer["measurersFont"]).IsNull()) {
						JsonIO jioF(v);
						measurersFont.Jsonize(jioF);
						if (measurersFont == Null) {
							measurersFont = StdFont(20);
						}
						//measurersFont.Height(measurersFont.GetHeight());
					}
					if (!(v = viewer["measurersLineWidth"]).IsNull()) {
						measurersLineWidth = v;
					}
					if (!(v = viewer["measurersArrowSize"]).IsNull()) {
						measurersArrowSize = v;
					}
					if (!(v = viewer["measurersArrowAngle"]).IsNull()) {
						measurersArrowAngle = (double)v * M_PI / 360.;
					}
				}
				if (!(v = j["fileExt"]).IsNull()) {
					fileExt = (String)v;
				}
				fileNameStyle = Detailed;
				if (!(v = j["fileNameStyle"]).IsNull()) {
					int style = v;
					if (style == Compact || style == Short83) fileNameStyle = (FileNameStyle)style;
				}
			}
		}
	}

	static void Load() {
		RestoreDefault();
		LoadFromJsonFile(Settings::settings, GetExeDirFile(SETTINGS_FILENAME));
		if (tools.GetCount() == 0) {
			tools.Add(Tool(Tool::Drill, 3.2, 10., 6000, 0, 0, 3.2, 0.));
		}
	}
	static void Save() {
		FileOut out(GetExeDirFile(SETTINGS_FILENAME));
		out.Put(StoreAsJson(Settings::settings, true));
		out.Close();
	}
	
	static void RestoreDefault() {
		viewerBG = Color(240, 240, 255);
		drillColor = Blue;
		threadColor = Red;
		threadLineWidth = 1.;
		drillLineWidth = 2.;
		measurersColor = Black;
		measurersFont = StdFont(15);
		measurersLineWidth = 1.;
		measurersArrowSize = 15.;
		measurersArrowAngle = M_PI / 10.;
		fileExt = "TAP";
		fileNameStyle = Detailed;
	}
	
	static inline Vector<Tool> tools;
	static inline Color viewerBG = Color(240, 240, 255);
	static inline Color drillColor = Blue;
	static inline double drillLineWidth = 2.;
	static inline Color threadColor = Red;
	static inline double threadLineWidth = 1.;
	static inline Color measurersColor = Black;
	static inline Font measurersFont = StdFont(15);
	static inline double measurersLineWidth = 1.;
	static inline double measurersArrowSize = 15.;
	static inline double measurersArrowAngle = M_PI / 10.;
	static inline String fileExt = "TAP";
	static inline FileNameStyle fileNameStyle = Detailed;
};

Settings Settings::settings;
#endif
