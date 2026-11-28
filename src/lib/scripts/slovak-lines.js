/*
   SPDX-FileCopyrightText: 2023 Volker Krause <vkrause@kde.org>
   SPDX-FileCopyrightText: 2023 David Pilarčík <meow@charliecat.space>
   SPDX-License-Identifier: LGPL-2.0-or-later
*/

const regExMap = {};
regExMap['en_US'] = [];
regExMap['en_US']['departure'] = /Departure: +(.*) \S+, (\d\d\.\d\d\.\d{4} \d\d:\d\d)/;
regExMap['en_US']['arrival'] = /Arrival: +(.*) \S+, (\d\d\.\d\d\.\d{4} \d\d:\d\d)/;
regExMap['en_US']['platform'] = /Platform: +(\S.*)/;
regExMap['en_US']['seat'] = /Seat: +(\S.*)/
regExMap['en_US']['busLine'] = /Bus line no: +(.*) /
regExMap['en_US']['category'] = /Category: +(.*)/
regExMap['en_US']['brand'] = /Brand: \s+ +(.*)/

regExMap['sk_SK'] = [];
regExMap['sk_SK']['departure'] = /Odchod: +(.*) \S+, (\d\d\.\d\d\.\d{4} \d\d:\d\d)/;
regExMap['sk_SK']['arrival'] = /Príchod: +(.*) \S+, (\d\d\.\d\d\.\d{4} \d\d:\d\d)/;
regExMap['sk_SK']['platform'] = /Nástupište: +(\S.*)/;
regExMap['sk_SK']['seat'] = /Sedadlo: +(\S.*)/
regExMap['sk_SK']['busLine'] = /Autobusová linka č.: +(.*) /
regExMap['sk_SK']['category'] = /kategória: +(.*)/
regExMap['sk_SK']['brand'] = /Značka: \s+ +(.*)/

function extractPass(pass, node) {
	let res = node.result[0];
    res.reservationFor = JsonLd.newObject("BusTrip");
	res.reservationFor.departureTime = JsonLd.toDateTime(pass.field["date"].value + ' ' + pass.field["origin"].value, "dd.MMM hh:mm", "en");
	let originStopName = pass.field["origin_long"]?.value ?? null;
	if (!originStopName && pass.field.hasOwnProperty("origin_platform_long")) {
		let [stopName, platform] = pass.field["origin_platform_long"].value.split(" / ");
		originStopName = stopName
		res.reservationFor.departurePlatform = platform;
	} else if (pass.field.hasOwnProperty("platform")) {
		res.reservationFor.departurePlatform = pass.field["platform"].value;
	}
    res.reservationFor.departureBusStop = {
        '@type': 'BusStation',
        name: originStopName,
        address: {
            '@type': 'PostalAddress',
            addressLocality: pass.field["origin"].label
        },
        geo: {
            '@type': 'GeoCoordinates',
            latitude: pass.locations[0].latitude,
            longitude: pass.locations[0].longitude
        }
    }
    res.reservationFor.arrivalTime =  JsonLd.toDateTime(pass.field["date"].value + ' ' + pass.field["destination"].value, "dd.MMM hh:mm", "en");
    res.reservationFor.arrivalBusStop = {
        '@type': 'BusStation',
        name: pass.field["destination_long"].value,
        address: {
            '@type': 'PostalAddress',
            addressLocality: pass.field["destination"].label
        }
	};
	let [tariff, seat] = pass.field["tariff"].value.split("/");
    res.reservedTicket.name = tariff;
    res.reservedTicket.ticketedSeat = {
        '@type': 'Seat',
        seatNumber: seat
	};
    res.reservationFor.provider = { "@type": "Organization", name: pass.field["brand"]?.value ?? pass.field["carrier"]?.value }
    return res;
}

function extractLegacyTicket(text, barcode) {
    let res = JsonLd.newBusReservation();
    res.underName.name = text.match(/^.*?: +(.*?)  /)[1];
    res.reservationNumber = barcode.content;

	for (let locale in regExMap) {
		if (!text.match(regExMap[locale]['departure']))
			continue

		const dep = text.match(regExMap[locale]['departure']);
    	res.reservationFor.departureBusStop.name = dep[1];
    	res.reservationFor.departureTime = JsonLd.toDateTime(dep[2], 'dd.MM.yyyy hh:mm', 'en');

    	const arr = text.match(regExMap[locale]['arrival']);
    	res.reservationFor.arrivalBusStop.name = arr[1];
    	res.reservationFor.arrivalTime = JsonLd.toDateTime(arr[2], 'dd.MM.yyyy hh:mm', 'en');

    	res.reservationFor.departurePlatform = text.match(regExMap[locale]['platform'])[1].replace("Platform", "").trim();
    	res.reservedTicket.ticketedSeat.seatNumber = text.match(regExMap[locale]['seat'])[1];
    	res.reservationFor.busNumber = text.match(regExMap[locale]['busLine'])[1].trim();
    	res.reservedTicket.ticketToken = 'qrCode:' + barcode.content;
    	let ticketCategory = text.match(regExMap[locale]['category'])
    	res.reservedTicket.name = ticketCategory ? ticketCategory[1] : undefined;
    	res.reservationFor.provider = { "@type": "Organization", name: text.match(regExMap[locale]['brand'])[1] }
	}

	ExtractorEngine.extractPrice(text, res);

    return res;
}

function extractCardTicket(page, barcode) {
	let res = JsonLd.newBusReservation();
	res.reservationNumber = barcode.content;
	res.reservedTicket.ticketToken = 'qrCode:' + barcode.content;

	const departure = page.textInRect(0.0, 0.165, 0.30, 0.25).split('\n').map(l => l.trim()).filter(l => l);
	res.reservationFor.departureBusStop.name = departure[1] + ', ' + departure[2];
	res.reservationFor.departureBusStop.address.addressLocality = departure[1];
	let departureTime = JsonLd.toDateTime(departure[3] + ' ' + departure[0], 'dddd, d. M. yyyy hh:mm', 'en');
	// escape when we can't parse the departure time, as not to make other expensive parsing steps for nothing
	if (isNaN(departureTime.getTime())) return null;
	res.reservationFor.departureTime = departureTime;

	const nameLines = page.textInRect(0.0, 0.08, 0.45, 0.17).split('\n').map(l => l.trim()).filter(l => l);
	res.reservedTicket.name = nameLines[0];
	res.underName.name = nameLines.slice(1).join(' ');

	const arrival = page.textInRect(0.55, 0.165, 0.80, 0.25).split('\n').map(l => l.trim()).filter(l => l);
	res.reservationFor.arrivalBusStop.name = arrival[1] + ', ' + arrival[2];
	res.reservationFor.arrivalBusStop.address.addressLocality = arrival[1];
	res.reservationFor.arrivalTime = JsonLd.toDateTime(arrival[3] + ' ' + arrival[0], 'dddd, d. M. yyyy hh:mm', 'en');

	const line = page.textInRect(0.35, 0.22, 0.50, 0.25).match(/(\S+)\s+(\S+)/);
	if (line)
		res.reservationFor.busNumber = line[2];

	const bottomRow = page.textInRect(0.0, 0.26, 0.80, 0.295).replace(/\n/g, ' ');
	const bottomMatch = bottomRow.match(/Platform\s+(\S+)\s+Seat\s+(\S+)\s+(.*?)\s+Bus\s+(\S+)/);
	if (bottomMatch) {
		res.reservationFor.departurePlatform = bottomMatch[1];
		res.reservedTicket.ticketedSeat.seatNumber = bottomMatch[2];
		res.reservationFor.provider.name = bottomMatch[3];
		res.reservationFor.busName = 'Bus ' + bottomMatch[4];
	}

	return res;
}

function extractTicket(pdf, node, barcode) {
	const page = pdf.pages[barcode.location];
	const text = page.text;

	for (let locale in regExMap) {
		if (text.match(regExMap[locale]['departure']))
			return extractLegacyTicket(text, barcode);
	}

	return extractCardTicket(page, barcode);
}
