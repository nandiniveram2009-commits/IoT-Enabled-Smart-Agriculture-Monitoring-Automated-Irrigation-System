% Step 5: Predictive Irrigation Dry-Down Regression (ThingSpeak MATLAB Analysis)
readChannelID   = 1234567;                  % Replace with Sensor Channel ID
readAPIKey      = 'YOUR_READ_API_KEY';
analyticsChanID = 7654321;                  % Separate Channel for Predictions
analyticsKey    = 'YOUR_ANALYTICS_WRITE_KEY';

MOISTURE_THRESHOLD = 35;                    % Irrigation trigger (%)

[data, timeStamps] = thingSpeakRead(readChannelID, ...
    'Fields', [1 2 3 5], 'NumPoints', 120, 'ReadKey', readAPIKey);

temp = data(:, 1);
hum  = data(:, 2);
soil = data(:, 3);
pump = data(:, 4);

valid = ~isnan(soil);
soil = soil(valid);
timeStamps = timeStamps(valid);
pump = pump(valid);

% Isolate data AFTER the last irrigation event
lastPumpIdx = find(pump == 1, 1, 'last');
if ~isempty(lastPumpIdx) && lastPumpIdx < length(soil) - 5
    soilSeg = soil(lastPumpIdx+1:end);
    timeSeg = timeStamps(lastPumpIdx+1:end);
else
    soilSeg = soil;
    timeSeg = timeStamps;
end

tHours = hours(timeSeg - timeSeg(1));
p = polyfit(tHours, soilSeg, 1);
slopePerHour = p(1);

currentSoil = soilSeg(end);

if currentSoil <= MOISTURE_THRESHOLD
    hoursToNext = 0;
elseif slopePerHour >= -0.05
    hoursToNext = 24;
else
    latestTemp = temp(find(~isnan(temp), 1, 'last'));
    latestHum  = hum(find(~isnan(hum), 1, 'last'));
    stressFactor = 1.0;
    if ~isempty(latestTemp) && ~isempty(latestHum) && latestTemp > 32 && latestHum < 40
        stressFactor = 1.20;
    end
    hoursToNext = (currentSoil - MOISTURE_THRESHOLD) / (abs(slopePerHour) * stressFactor);
end

fprintf('Soil: %.1f%% | Rate: %.2f %%/hr | Next Irrigation: %.2f hrs\n', ...
        currentSoil, slopePerHour, hoursToNext);

thingSpeakWrite(analyticsChanID, [round(hoursToNext, 2), round(slopePerHour, 3)], ...
    'Fields', [1 2], 'WriteKey', analyticsKey);