#include <vector>

#include "HtmlGenerator.h"
#include "../MyWebServer.h"
#include "ESPmDNS.h"
#include "NeohubZoneManager.h"
#include "ValveManager.h"

extern void republishConfiguration();


void CMyWebServer::respondWithHeatingConfigPage(AsyncWebServerRequest *request) {
  AsyncResponseStream *response= this->startHttpHtmlResponse(request);

  HtmlGenerator html(response);
  html.navbar(NavbarPage::Config);

  html.element("form", "method='post'", [this, &html]{
    html.blockLayout([this, &html] {

      html.block("Room Zones", "class='content flex-wrap'", [this, &html]{
        html.fieldTable( [this, &html] {
          html.print("<thead></tr><th style='width: 21px'></th><th style='min-width: 8em'>Active</th><th class='delete-header'></th></tr></thead>");
          html.element("tbody", "class='dragDropListAcross'", [this, &html]{
            html.element("tr", "class='template-row'", [this,&html]{
              html.print("<td class='handle seq'/>0</td><td>");
              html.select("name='zone_a'", [this, &html]{
                generateZoneOptions(html, 0);
              });
              html.print("</td>");
              html.print("<td class='delete-row'></td>");
            });
            int i = 0;
            for (NeohubZone z: NeohubZoneManager.getActiveZones()) {
              html.element("tr", [this, &html, i, z]{
                html.print("<td class='handle seq'/>");
                html.print(String(i+1).c_str());
                html.print("</td>");
                html.fieldTableSelect("name='zone_a'", [this, &html, z]{
                  this->generateZoneOptions(html, z.id);
                });
                html.print("<td class='delete-row'></td>");
              });
              i++;
            }
            html.print("<tr class='add-row'><td colspan=99><div></div></td></tr>");
          });
        });
        html.fieldTable( [this, &html] {
          html.print("<thead></tr><th style='width: 21px'></th><th style='min-width: 8em'>Monitored</th><th class='delete-header'></th></tr></thead>");
          html.element("tbody", "class='dragDropListAcross'", [this, &html]{
            html.element("tr", "class='template-row'", [this,&html]{
              html.print("<td class='handle seq'/>0</td><td>");
              html.select("name='zone_m'", [this, &html]{
                generateZoneOptions(html, 0);
              });
              html.print("</td>");
              html.print("<td class='delete-row'></td>");
            });
            int i = 0;
            for (NeohubZone z: NeohubZoneManager.getMonitoredZones()) {
              html.element("tr", [this, &html, i, z]{
                html.print("<td class='handle seq'/>");
                html.print(String(i+1).c_str());
                html.print("</td>");
                html.fieldTableSelect("name='zone_m'", [this, &html, z]{
                  this->generateZoneOptions(html, z.id);
                });
                html.print("<td class='delete-row'></td>");
              });
              i++;
            }
            html.print("<tr class='add-row'><td colspan=99><div></div></td></tr>");
          });
        });
      });

      html.block("Heating Parameters", [this, &html]{
        html.fieldTable( [this, &html] {
          html.fieldTableRow("Room Setpoint", [&html]{
            html.fieldTableInput("name='setpoint' type='text' class='num-3em'", Config.getRoomSetpoint(), 1);
            html.print("<td>&deg;C</td>");
          });

          html.fieldTableRow("Control Mode", [&html]{
            html.element("td", "colspan=3", [&html]{
              html.select("name='mode' onchange='toggleHeatingControlFields()'", [&html]{
                html.option("0", "Room Temperature Control", Config.getControlMode() == ValveManagerControlMode::RoomTemperatureControl);
                html.option("1", "Weather Compensation", Config.getControlMode() == ValveManagerControlMode::WeatherCompensation);
                html.option("2", "Hybrid", Config.getControlMode() == ValveManagerControlMode::Hybrid);
              });
            });
          });

          String wcFieldDisplay = 
            Config.getControlMode() == ValveManagerControlMode::WeatherCompensation 
            || Config.getControlMode() == ValveManagerControlMode::Hybrid 
            ? nullptr : "style='display: none'";
          html.fieldTableRow("Balance Point", wcFieldDisplay.c_str(), nullptr, [&html]{
            html.fieldTableInput("name='wc-bp' type='text' class='num-3em'", Config.getWeatherControlBalancePoint(), 1);
            html.print("<td>&deg;C</td>");
          });
          html.fieldTableRow("Design Point", wcFieldDisplay.c_str(), nullptr, [&html]{
            html.fieldTableInput("name='wc-oat' type='text' class='num-3em'", Config.getWeatherControlDesignOat(), 1);
            html.print("<td>&deg;C outside &rArr;");
            html.input("name='wc-flow' type='text' class='num-3em'", Config.getWeatherControlDesignFlow(), 1);
            html.print("&deg;C flow</td>");
          });
          html.fieldTableRow("Slope", wcFieldDisplay.c_str(), nullptr, [&html]{
            double slope = (Config.getWeatherControlDesignFlow() - Config.getWeatherControlBalancePoint()) / (Config.getWeatherControlBalancePoint() - Config.getWeatherControlDesignOat());
            html.printf("<td>%.2f</td>", slope);
          });
          html.fieldTableRow("Exponent", wcFieldDisplay.c_str(), nullptr, [&html]{
            html.fieldTableInput("name='wc-exp' type='text' class='num-3em'", Config.getWeatherControlExponent(), 2);
            html.print("<td>(1 = linear, > 1 - slower flow increase) </td>");
          });
          String hybirdFieldDisplay = Config.getControlMode() == ValveManagerControlMode::Hybrid ? nullptr : "style='display: none'";
          html.fieldTableRow("Room Influence &plusmn;", hybirdFieldDisplay.c_str(), nullptr, [&html]{
            html.fieldTableInput("name='hybrid-influence' type='text' class='num-3em'", Config.getHybridTweakBandWidth(), 1);
            html.print("<td>&deg;C flow</td>");
          });

          String roomFieldDisplay = 
            Config.getControlMode() == ValveManagerControlMode::RoomTemperatureControl 
            ||Config.getControlMode() == ValveManagerControlMode::Hybrid
            ? nullptr : "style='display: none'";
          html.fieldTableRow("Proportional Gain", roomFieldDisplay.c_str(), nullptr, [&html]{
            html.fieldTableInput("name='room-pg' type='text' class='num-3em'", Config.getRoomProportionalGain(), 1);
            html.print("<td>&deg;C flow per &deg;C room temperature</td>");
          });
          html.fieldTableRow("Integral Time", roomFieldDisplay.c_str(), nullptr, [&html]{
            html.fieldTableInput("name='room-is' type='text' class='num-3em'", Config.getRoomIntegralMinutes(), 1);
            html.print("<td>minutes for 1x proportional gain</td>");
          });

        });
      });

      html.block("Manifold<br>Configuration", [this, &html]{
        html.fieldTable( [this, &html] {
          html.fieldTableRow("Flow Range", [&html]{
            html.fieldTableInput("name='flow-setpoint-min' type='text' class='num-3em'", Config.getFlowMinSetpoint(), 1);
            html.print("<td>&mdash;");
            html.input("name='flow-setpoint-max' type='text' class='num-3em'", Config.getFlowMaxSetpoint(), 1);
            html.print("&deg;C</td>");
          });
          html.fieldTableRow("Demand Add-On", [&html]{
            html.fieldTableInput("name='flow-add-on' type='text' class='num-3em'", Config.getFlowAddOn(), 1);
            html.print("<td>&deg;C</td>");
          });
          html.fieldTableRow("Fallback Flow", [&html] {
            html.fieldTableInput("name='fallback-flow' type='text' class='num-3em'", Config.getFallbackFlow(), 1);
            html.print("<td>&deg;C (used in case of sensor failure)</td>");
          });
          html.fieldTableRow("Proportional Gain", [&html]{
            html.fieldTableInput("name='flow-pg' type='text' class='num-3em'", Config.getFlowProportionalGain(), 1);
            html.print("<td>% per &deg;C flow temperature</td>");
          });
          html.fieldTableRow("Integral Time", [&html]{
            html.fieldTableInput("name='flow-is' type='text' class='num-3em'", Config.getFlowIntegralSeconds(), 1);
            html.print("<td>seconds for 1x proportional gain</td>");
          });
        });
      });

      html.block("Valve<br>Configuration", [this, &html]{
        html.fieldTable( [this, &html] {
          html.fieldTableRow("Valve Direction", [&html]{
            html.fieldTableSelect("colspan=3", "name='valve-direction'", [&html]{
              html.option("0", "Standard (clockwise)",  Config.getFlowValveInverted() == false);
              html.option("1", "Inverted (counter-clockwise)",  Config.getFlowValveInverted() == true);
            });
          });
          html.fieldTableRow("Zone Valve Delay", [&html]{
            html.fieldTableInput("name='valve-delay' type='text' class='num-3em'", Config.getZoneValveDelaySeconds());
            html.print("<td>Seconds</td>");
            html.print("<td style='width: 100px'></td>");
          });
        });
      });

      html.block("Sensor Names",
        [&html] {
          html.print("<a class='sensor-scan' href='#' onclick='sendCommand({command:\"SensorScan\"})'>Scan</a>");
        },
        [this, &html]{
          html.fieldTable( [this, &html] {
            html.print("<thead></tr><th>Sensor Id</th><th>Temp.</th><th>Name</th><th class='delete-header'></th></tr></thead>");
            html.element("tbody", "class='dragDropList'", [this, &html]{
              int sensorCount = SensorMap.getCount();
              for (int i = 0; i < sensorCount; i++) {
                SensorMapEntry * entry = SensorMap[i];
                String fieldParameter = "name='s-" + entry->id + "' type='text'";
                html.fieldTableRow(entry->id.c_str(), "class='handle'", [this, &html, fieldParameter, entry]{
                  html.print("<td id='"); html.print(entry->id.c_str()); html.print("-temp' class='has-data'>");
                  float temperature = std::numeric_limits<float>::quiet_NaN();
                  OneWireSensor * sensor = OneWireManager.getSensor(entry->id.c_str());
                  if (sensor) temperature = sensor->calibratedTemperature();
                  if (!isnan(temperature)) html.print(String(temperature, 1).c_str());
                  html.print("</td>");
                  html.fieldTableInput(fieldParameter.c_str(), entry->name.c_str());
                  html.print("<td class='delete-row'></td>");
                });
              }
            });
          });
        }
      );

      html.block("Sensor Functions", [this, &html]{
        html.fieldTable( [this, &html] {
          html.fieldTableRow("Input temperature", [this, &html]{
            html.fieldTableSelect("name='sensor-input'", [this, &html]{
              this->generateSensorOptions(html, Config.getInputSensorId());
            });
          });
          html.fieldTableRow("Flow temperature", [this, &html]{
            html.fieldTableSelect("name='sensor-flow'", [this, &html]{
              this->generateSensorOptions(html, Config.getFlowSensorId());
            });
          });
          html.fieldTableRow("Return temperature", [this, &html]{
            html.fieldTableSelect("name='sensor-return'", [this, &html]{
              this->generateSensorOptions(html, Config.getReturnSensorId());
            });
          });
        });
      });

    }); // block layout
    html.footer();

    html.print("<button type='submit' class='call-to-action-button save-button'>Save Changes</button>");
  }); // </form>

  html.print("<script>setInterval(monitorPage_refreshData, 5000)</script>");
  finishHttpHtmlResponse(response);
  request->send(response);
}

void CMyWebServer::generateSensorOptions(HtmlGenerator &html, const String &selectedSensor)
{
  int sensorCount = SensorMap.getCount();
  html.option("", "Not Selected", false);
  for (int i = 0; i < sensorCount; i++)
  {
    SensorMapEntry *entry = SensorMap[i];
    html.option(entry->id.c_str(), entry->name.c_str(), /* selected: */ selectedSensor == entry->id);
  }
}

void CMyWebServer::generateZoneOptions(HtmlGenerator &html, int selectedZone)
{
  std::vector<NeohubZone> zones = NeohubZoneManager.getAllZones();
  html.option("", "Not Selected", false);
  for (NeohubZone& i: zones)
  {
    html.option(String(i.id).c_str(), i.name.c_str(), /* selected: */ selectedZone == i.id);
  }
}

bool update(double oldValue, void (CConfig::*setter)(const double&), String newValueAsString) {
  
  double newValue;
  if (newValueAsString.length() == 0) {
    newValue = std::numeric_limits<double>::quiet_NaN();
  } else {
    newValue = newValueAsString.toDouble();
  }

  if (isnan(oldValue) && isnan(newValue)) return false;
  if (oldValue == newValue) return false;
  (Config.*setter)(newValue);
  return true;
}

bool update(bool oldValue, void (CConfig::*setter)(const bool&), bool newValue) {
  if (oldValue == newValue) return false;
  (Config.*setter)(newValue);
  return true;
}

bool update(int oldValue, void (CConfig::*setter)(const long&), long newValue) {
  if (oldValue == newValue) return false;
  (Config.*setter)(newValue);
  return true;
}

void CMyWebServer::processHeatingConfigPagePost(AsyncWebServerRequest *request) {

  int sensorIndex = 0;
  bool pidReconfigured = false;       // Flag to determine if the PID controller ocnfiguration
                                      // has to be reloaded
  bool flowRangeReconfigured = false; // Flag to determine if the flow range in the
                                      // controller has to be updated

  NeohubZoneManager.clearActiveZones();
  NeohubZoneManager.clearMonitoredZones();

  int count = request->params();
  for (int i = 0; i < count; i++) {
    const AsyncWebParameter* p = request->getParam(i);
    if (!p->isPost()) continue;   // Ignore parameters that are not postback parameters
    const String & key = p->name();

    // Process the key-value pair
    if (key.startsWith("s-")) {
      // Handle sensor name updates
      SensorMap.updateAtIndex(sensorIndex++, key.substring(2), p->value());
    }
    else if (key == "mode") {
      pidReconfigured |= update(Config.getControlModeAsInt(), &CConfig::setControlModeAsInt, p->value().toInt());
    }
    else if (key == "setpoint") {
      pidReconfigured |= update(Config.getRoomSetpoint(), &CConfig::setRoomSetpoint, p->value());
    }
    else if (key == "room-pg") {
      pidReconfigured |= update(Config.getRoomProportionalGain(), &CConfig::setRoomProportionalGain, p->value());
    }
    else if (key == "room-is") {
      pidReconfigured |= update(Config.getRoomIntegralMinutes(), &CConfig::setRoomIntegralMinutes, p->value());
    }
    else if (key == "wc-bp") {
      pidReconfigured |= update(Config.getWeatherControlBalancePoint(), &CConfig::setWeatherControlBalancePoint, p->value());
    }
    else if (key == "wc-oat") {
      pidReconfigured |= update(Config.getWeatherControlDesignOat(), &CConfig::setWeatherControlDesignOat, p->value());
    }
    else if (key == "wc-flow") {
      pidReconfigured |= update(Config.getWeatherControlDesignFlow(), &CConfig::setWeatherControlDesignFlow, p->value());
    }
    else if (key == "wc-exp") {
      pidReconfigured |= update(Config.getWeatherControlExponent(), &CConfig::setWeatherControlExponent, p->value());
    }
    else if (key == "hybrid-influence") {
      pidReconfigured |= update(Config.getHybridTweakBandWidth(), &CConfig::setHybridTweakBandWidth, p->value());
    }
    else if (key == "fallback-flow") {
      pidReconfigured |= update(Config.getFallbackFlow(), &CConfig::setFallbackFlow, p->value());
    }
    else if (key == "flow-setpoint-min") {
      flowRangeReconfigured |= update(Config.getFlowMinSetpoint(), &CConfig::setFlowMinSetpoint, p->value());
    }
    else if (key == "flow-setpoint-max") {
      flowRangeReconfigured |= update(Config.getFlowMaxSetpoint(), &CConfig::setFlowMaxSetpoint, p->value());
    }
    else if (key == "flow-add-on") {
      update(Config.getFlowAddOn(), &CConfig::setFlowAddOn, p->value());
    }
    else if (key == "flow-pg") {
      pidReconfigured |= update(Config.getFlowProportionalGain(), &CConfig::setFlowProportionalGain, p->value());
    }
    else if (key == "flow-is") {
      pidReconfigured |= update(Config.getFlowIntegralSeconds(), &CConfig::setFlowIntegralSeconds, p->value());
    }
    else if (key == "valve-direction") {
      pidReconfigured |= update(Config.getFlowValveInverted(), &CConfig::setFlowValveInverted, (bool) p->value().toInt());
    }
    else if (key == "valve-delay") {
      update(Config.getZoneValveDelaySeconds(), &CConfig::setZoneValveDelaySeconds, p->value().toInt());
    }
    else if (key == "sensor-input") {
      Config.setInputSensorId(p->value());
    }
    else if (key == "sensor-flow") {
      Config.setFlowSensorId(p->value());
    }
    else if (key == "sensor-return") {
      Config.setReturnSensorId(p->value());
    }
    else if (key == "zone_a") {
      int id = p->value().toInt();
      NeohubZoneData *z = NeohubZoneManager.getZoneData(id);
      if (z) {
        NeohubZoneManager.addActiveZone(z->zone);
      };
    }
    else if (key == "zone_m") {
      int id = p->value().toInt();
      NeohubZoneData *z = NeohubZoneManager.getZoneData(id);
      if (z) {
        if (NeohubZoneManager.hasActiveZone(z->zone.id)) break;
        NeohubZoneManager.addMonitoredZone(z->zone);
      }
    }
  }

  SensorMap.removeFromIndex(sensorIndex); // Remove any remaining sensors
  Config.save();
  republishConfiguration();
  if (pidReconfigured) {
    ValveManager.loadConfig();
    // includes loading the flow range
  }
  else if (flowRangeReconfigured) {
    ValveManager.setFlowSetpointRange(Config.getFlowMinSetpoint(), Config.getFlowMaxSetpoint());
  }

  // After processing POST, respond with the config page again
  respondWithHeatingConfigPage(request);

}

