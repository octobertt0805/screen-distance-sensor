function doGet(e) {
  try {
    var ss = SpreadsheetApp.getActiveSpreadsheet();
    var sheet = ss.getSheetByName("Distance Sensor") || ss.getSheets()[0];

    if (sheet.getLastRow() === 0) {
      sheet.appendRow(["Date", "Time", "Distance", "Status"]);
    }

    var params = (e && e.parameter) ? e.parameter : {};
    var distance = params.distance !== undefined ? params.distance : "";
    var status = params.status !== undefined ? params.status : "";

    var now = new Date();
    var tz = Session.getScriptTimeZone() || "Asia/Bangkok";
    var dateStr = Utilities.formatDate(now, tz, "yyyy-MM-dd");
    var timeStr = Utilities.formatDate(now, tz, "HH:mm:ss");

    sheet.appendRow([dateStr, timeStr, distance, status]);

    return ContentService
      .createTextOutput(JSON.stringify({
        result: "success",
        date: dateStr,
        time: timeStr,
        distance: distance,
        status: status
      }))
      .setMimeType(ContentService.MimeType.JSON);

  } catch (err) {
    return ContentService
      .createTextOutput(JSON.stringify({
        result: "error",
        message: err.toString()
      }))
      .setMimeType(ContentService.MimeType.JSON);
  }
}