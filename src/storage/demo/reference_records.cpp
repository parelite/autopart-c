#include "storage/demo/reference_records.h"
#include "sales/sale.h"
#include "storage/document_records.h"

#include <format>

namespace autopart::demo {
namespace {
void add_branches(Database& database) {
    database.execute(R"SQL(
        UPDATE branches SET name='Newark', address='1 Raymond Plaza West', city='Newark', postcode='07102',
            state='NJ - NEW JERSEY', telephone='555-301-0100' WHERE code='BR01' AND name='Main branch';
        INSERT OR IGNORE INTO branches VALUES
            ('BR02','Paterson','255 McLean Boulevard','Paterson','07504','NJ - NEW JERSEY','555-302-0200'),
            ('BR03','Elizabeth','640 Spring Street','Elizabeth','07201','NJ - NEW JERSEY','555-303-0300'),
            ('BR04','Jersey City','120 Communipaw Avenue','Jersey City','07304','NJ - NEW JERSEY','555-304-0400');
    )SQL");
}

void add_customers(Database& database) {
    database.execute(R"SQL(
        INSERT OR IGNORE INTO customers VALUES
            ('A020','Brookside Motors','18 Mill Road','Paterson','07501','NJ - NEW JERSEY','Dana Brooks','555-210-4471','Dana Brooks','accounts@brooksidemotors.example','ACCOUNT',250000,'','BR02'),
            ('A030','Hudson Valley Garage','402 River Street','Hoboken','07030','NJ - NEW JERSEY','Marco Ruiz','555-330-1180','Elena Ruiz','office@hudsonvalleygarage.example','ACCOUNT',150000,'','BR04'),
            ('B105','Bayonne Truck Parts','77 Port Avenue','Bayonne','07002','NJ - NEW JERSEY','Ray Osei','555-418-0092','Ray Osei','ray@bayonnetruck.example','ACCOUNT',500000,'','BR04'),
            ('C001','Cash Sale Customer','Counter sale','Newark','07112','NJ - NEW JERSEY','','','','','CASH',0,'Walk-in cash customer','BR01'),
            ('M210','Metro Fleet Services','9 Commerce Way','Elizabeth','07201','NJ - NEW JERSEY','Priya Shah','555-622-7310','Tom Grant','fleet@metrofleet.example','ACCOUNT',1000000,'','BR03'),
            ('S340','Summit Auto Repair','1250 Springfield Ave','Summit','07901','NJ - NEW JERSEY','Lee Carter','555-273-6604','Lee Carter','lee@summitauto.example','CASH',0,'','BR03');
    )SQL");
}

void add_parts(Database& database) {
    database.execute(R"SQL(
        INSERT OR IGNORE INTO parts VALUES
            ('OILFLT010','Oil Filter',695,895,350),
            ('AIRFLT220','Air Filter Element',1450,1890,350),
            ('SPKPLG004','Spark Plug Iridium',825,1099,350),
            ('WIPBLD022','Wiper Blade 22in',1199,1550,350),
            ('BATT075','Battery 075 12V 60Ah',8995,11500,350),
            ('BRKDSC310','Brake Disc 310mm',3850,4975,350),
            ('DENPAD002','Brake Pads Rear',1095,1420,350);
        INSERT OR IGNORE INTO branch_stock VALUES
            ('BR01','OILFLT010','A2B1C',48),('BR01','AIRFLT220','A2B3A',22),('BR01','SPKPLG004','B1A2D',96),
            ('BR01','WIPBLD022','C3A1B',30),('BR01','BATT075','D1A1A',8),('BR01','BRKDSC310','A1A5B',14),
            ('BR01','DENPAD002','A1A5C',36),
            ('BR02','DENPAD002','A1B2A',12),('BR02','OILFLT010','A2A4B',60),('BR02','SPKPLG004','B2A1A',40),
            ('BR03','BRKDSC310','A1C1A',6),('BR03','BATT075','D1B2A',5),('BR03','WIPBLD022','C1A3B',18),
            ('BR04','OILFLT010','A3A1A',24),('BR04','AIRFLT220','A3B2C',15);
        INSERT INTO movements(branch,part,date,type,document,quantity,balance,description)
            SELECT branch,part,'2026-05-15','REC','OPENING',stock,stock,'Reference demo opening stock' FROM branch_stock s
            WHERE part<>'DENPAD001' AND stock>0 AND NOT EXISTS (SELECT 1 FROM movements m WHERE m.part=s.part AND m.branch=s.branch);
    )SQL");
}

void add_suppliers(Database& database) {
    database.execute(R"SQL(
        INSERT OR IGNORE INTO suppliers VALUES
            ('APX','Apex Brake & Friction','220 Industrial Pkwy','Edison','08837','732-555-0141','orders@apexbrake.example','AP-30881'),
            ('MFW','Metro Filters Wholesale','18 Port Reading Ave','Woodbridge','07095','732-555-0177','sales@metrofilters.example','MF-1120'),
            ('NSI','Northern Spark & Ignition','905 Route 46','Clifton','07013','973-555-0102','trade@northernspark.example','NS-4471'),
            ('EES','Eastline Electrical Supply','61 Ferry St','Newark','07105','973-555-0190','counter@eastline.example','EL-0093');
    )SQL");
}

void add_operators(Database& database) {
    database.execute(R"SQL(
        INSERT OR IGNORE INTO operators(code,name) VALUES
            ('JTN','Joan Neidhardt'),('ZMR','Zachary Martin'),('LHD','Lewis Harold'),('SPT','Sam Patel'),('RKL','Rachel Kline'),
            ('SD7847','Samuel Davis');
        UPDATE operators SET name = 'Samuel Davis' WHERE code = 'SD7847' AND name = 'Sam Dyer';
        -- PIN 1234, stored as SHA-256 of "CODE:PIN".
        UPDATE operators SET pin_hash = CASE code
            WHEN 'JTN' THEN '40e0fda0b8a7b1d0675473bdc2511c279c904add13e51bf0d6d8ecc4d38db109'
            WHEN 'ZMR' THEN 'b539d6d732580093f6ec7cc8e59b761a63ab72cb4356d4091e043a5bfec89ac6'
            WHEN 'LHD' THEN 'b807923f6e4e2fa72c7a66a0ca8822a91d9fe2e17910cd8274ad326984541703'
            WHEN 'SPT' THEN '0da6ded3d6f2199027d35d9325bc701b0fe603eadf2cdc7a184a5f874a04d385'
            WHEN 'RKL' THEN '40a650355fc801f4a4dacd24b399472741810c397b661f114b350db249cd9659'
            WHEN 'SD7847' THEN '9e1e412347eb533c3d4c707b57523e15d7a996e14f4f0d55e757227290cdef69' END
        WHERE pin_hash = '' AND code IN ('JTN','ZMR','LHD','SPT','RKL','SD7847');
    )SQL");
}

void add_part_on_order(Database& database) {
    database.execute(R"SQL(
        INSERT INTO movements(branch,part,date,type,document,quantity,balance,description)
            SELECT 'BR01','DENPAD001','2026-05-15','PORD','PO308630',2,stock,'Supplier order - on order' FROM branch_stock
            WHERE branch='BR01' AND part='DENPAD001' AND NOT EXISTS (SELECT 1 FROM movements WHERE type='PORD');
    )SQL");
}

void add_screenshot_invoice(Database& database, const std::string& number, int remaining_stock) {
    database.run(
        R"SQL(INSERT INTO documents
            SELECT ?,'INVOICE',code,name,address,city,postcode,state,'JTN','','CPU - Customer Pick Up',
            'Reference demo invoice','2026-05-15','09:18:56','',1250,44,1294,0,?,'BR01' FROM customers WHERE code='A010')SQL",
        number,
        "seed-" + number
    );
    insert_line(
        database,
        number,
        1,
        price_line(
            {.part = "DENPAD001",
             .description = "Brake Pads",
             .location = "A1A5A",
             .unit_price = 1250,
             .tax_basis_points = 350}
        )
    );
    insert_tender(database, number, {"Cash", 1294, "Reference demo payment"});
    insert_ledger_entry(
        database,
        "A010",
        {.reference = number, .document = number, .type = "INV", .date = "2026-05-15", .amount = 1294}
    );
    insert_ledger_entry(
        database,
        "A010",
        {.reference = "Paid May 15 26",
         .document = number,
         .type = "CSH",
         .date = "2026-05-15",
         .amount = -1294}
    );
    database.execute("UPDATE branch_stock SET stock=stock-1 WHERE branch='BR01' AND part='DENPAD001'");
    database.run(
        "INSERT INTO movements(branch,part,date,type,document,quantity,balance,description) VALUES "
        "('BR01','DENPAD001','2026-05-15','ISS',?,-1,?,'Reference demo sale')",
        number,
        remaining_stock
    );
}
}

void add_screenshot_records(Database& database) {
    database.execute(R"SQL(
        INSERT INTO settings VALUES ('initialized','true'),('demo','true');
        INSERT INTO customers VALUES ('A010','CoreyAnne''s Auto Service Center','4266 South Lawndale Ave',
            'Newark','07112','NJ - NEW JERSEY','Zachary Martin','555-303-2383','Lewis Harold',
            'joan.neidhardt@klipboard.com','CASH',0,'Reference demo customer from the supplied screenshots.','BR01');
        INSERT INTO parts VALUES ('DENPAD001','Brake Pads',1250,1622,350);
        INSERT INTO branch_stock VALUES ('BR01','DENPAD001','A1A5A',125);
        INSERT INTO movements(branch,part,date,type,document,quantity,balance,description)
            VALUES ('BR01','DENPAD001','2026-05-15','REC','OPENING',125,125,'Reference demo opening stock');
    )SQL");

    for (int sale_index = 0; sale_index < 3; ++sale_index) {
        add_screenshot_invoice(database, std::format("01IN{:06}", 95 + sale_index), 124 - sale_index);
    }
}

void add_reference_records(Database& database) {
    add_branches(database);
    add_customers(database);
    add_parts(database);
    add_suppliers(database);
    add_operators(database);
    add_part_on_order(database);
}
}
