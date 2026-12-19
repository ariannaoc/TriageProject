DELETE FROM triage_records;
DELETE FROM patients;
DELETE FROM users;
DELETE FROM centers;

DELETE FROM sqlite_sequence WHERE name IN ('centers', 'users', 'triage_records');

INSERT INTO centers (name, type, max_level, capacity, location, latitude, longitude) VALUES
    ('IAHULA - Instituto Autónomo Hospital Universitario de Los Andes', 'Hospital Tipo IV', 1, 150, 'Av. 16 de Septiembre, Sector Campo de Oro, Parroquia Caracciolo Parra Pérez, Mérida', 8.5892, -71.1578),
    ('Hospital Sor Juana Inés de la Cruz (Maternidad)', 'Hospital Tipo III', 2, 60, 'Av. Urdaneta, esquina con Av. 5, Sector Glorias Patrias, Parroquia Domingo Peña, Mérida', 8.5925, -71.1460),
    ('Ambulatorio Urbano Tipo III El Llano', 'Ambulatorio Urbano Tipo III', 3, 25, 'Av. Los Próceres, Urb. Las Tapias, Sector El Llano, Parroquia Osuna Rodríguez, Mérida', 8.5880, -71.1610),
    ('Ambulatorio Urbano Tipo I San Jacinto (PUMM)', 'Ambulatorio Urbano Tipo I', 4, 5, 'Sector San Jacinto, Plaza Bolívar de San Jacinto, Parroquia Jacinto Plaza, Mérida', 8.5745, -71.1610),
    ('Ambulatorio Urbano Tipo I Arquidiócesano', 'Ambulatorio Urbano Tipo I', 4, 5, 'Sector Belén / Centro, Calle 17 entre Av. 2 y 3, Parroquia Arias, Mérida', 8.6015, -71.1410),
    ('Ambulatorio Urbano Tipo I La Carabobo', 'Ambulatorio Urbano Tipo I', 4, 5, 'Sector Cuenca del Chama, Barrio Carabobo, Parroquia Jacinto Plaza, Mérida', 8.5695, -71.1480),
    ('IVSS Hospital Dr. Tulio Carnevalli Salvatierra', 'Hospital Tipo II', 2, 50, 'Av. Las Américas, Mérida', 8.5887, -71.1641),
    ('Hospital San Juan de Dios', 'Hospital Tipo II', 2, 40, 'Mérida, Estado Mérida', 8.5658, -71.2064),
    ('CAMIULA (Centro de Atención Médica Integral ULA)', 'Ambulatorio Urbano Tipo III', 3, 20, 'Av. Urdaneta, Sector El Encanto, Antigua Maternidad, Mérida', 8.5869, -71.1592),
    ('Ambulatorio Urbano Tipo III Los Curos', 'Ambulatorio Urbano Tipo III', 3, 20, 'Urbanización Los Curos, Mérida', 8.5642, -71.2013);

UPDATE centers SET
    nivel_complejidad = 5 - max_level,
    capacidad_total = capacity,
    cola_actual = 0;

UPDATE centers SET cola_actual = 12 WHERE center_id = 1;
UPDATE centers SET cola_actual = 6 WHERE center_id = 2;
UPDATE centers SET cola_actual = 4 WHERE center_id = 7;
UPDATE centers SET cola_actual = 3 WHERE center_id = 8;

INSERT INTO users (username, password_hash, role, center_id) VALUES
    ('iahula_admin',       '240be518fabd2724ddb6f04eeb1da5967448d7e831c08c8fa822809f74c720a9', 'ADMIN', 1),
    ('sorjuana_admin',     '8d969eef6ecad3c29a3a629280e686cf0c3f5d5a86aff3ca12020c923adc6c92', 'ADMIN', 2),
    ('elllano_admin',      '8d969eef6ecad3c29a3a629280e686cf0c3f5d5a86aff3ca12020c923adc6c92', 'ADMIN', 3),
    ('sanjacinto_admin',   '8d969eef6ecad3c29a3a629280e686cf0c3f5d5a86aff3ca12020c923adc6c92', 'ADMIN', 4),
    ('arquidiocesano_adm', '8d969eef6ecad3c29a3a629280e686cf0c3f5d5a86aff3ca12020c923adc6c92', 'ADMIN', 5),
    ('lacarabobo_admin',   '8d969eef6ecad3c29a3a629280e686cf0c3f5d5a86aff3ca12020c923adc6c92', 'ADMIN', 6),
    ('ivss_admin',         '8d969eef6ecad3c29a3a629280e686cf0c3f5d5a86aff3ca12020c923adc6c92', 'ADMIN', 7),
    ('sanjuandedios_adm',  '8d969eef6ecad3c29a3a629280e686cf0c3f5d5a86aff3ca12020c923adc6c92', 'ADMIN', 8),
    ('camiula_admin',      '8d969eef6ecad3c29a3a629280e686cf0c3f5d5a86aff3ca12020c923adc6c92', 'ADMIN', 9),
    ('loscuros_admin',     '8d969eef6ecad3c29a3a629280e686cf0c3f5d5a86aff3ca12020c923adc6c92', 'ADMIN', 10);

-- PACIENTES DE EJEMPLO (fechas relativas para que las tendencias de 7 días
-- sigan mostrando datos sin importar cuándo se ejecute el proyecto)
INSERT INTO patients (cedula, center_id, first_name, last_name, age, sex,
                      triage_level, triage_score, source, status,
                      admission_date, discharge_date, symptoms) VALUES
    ('V-20111222', 1, 'Ana Maria', 'Rojas', 34, 'F', 2, 70, 'SYSTEM', 'ADMITTED',
     datetime('now', '-1 day'), NULL, 'Dolor torácico moderado / Disnea de esfuerzo'),
    ('V-14222333', 1, 'Pedro Jose', 'Ramirez', 72, 'M', 1, 85, 'SYSTEM', 'ADMITTED',
     datetime('now', '-2 days'), NULL, 'Dolor torácico opresivo agudo (sospecha de SICA) / Disnea severa en reposo'),
    ('V-18555444', 1, 'Luisa Fernanda', 'Mora', 28, 'F', 3, 55, 'MANUAL', 'DISCHARGED',
     datetime('now', '-4 days'), datetime('now', '-3 days'), 'Cólico abdominal severo / Dolor abdominal agudo e intenso'),
    ('V-15666777', 2, 'Jose Gregorio', 'Rivas', 42, 'M', 2, 65, 'SYSTEM', 'ADMITTED',
     datetime('now', '-1 day'), NULL, 'Fractura expuesta o trauma con compromiso vascular'),
    ('V-12999888', 2, 'Mariana', 'Paredes', 29, 'F', 3, 55, 'SYSTEM', 'DISCHARGED',
     datetime('now', '-3 days'), datetime('now', '-2 days'), 'Cólico abdominal severo / Dolor abdominal agudo e intenso | Factores de riesgo: Embarazo o Postparto'),
    ('V-17333444', 3, 'Carlos Eduardo', 'Mendoza', 68, 'M', 2, 75, 'SYSTEM', 'ADMITTED',
     datetime('now', '-2 days'), NULL, 'Dolor torácico opresivo agudo (sospecha de SICA) / Disnea severa en reposo | Factores de riesgo: Edad Vulnerable (> 65 años)'),
    ('V-21000555', 4, 'Maria Jose', 'Contreras', 25, 'F', 4, 35, 'MANUAL', 'ADMITTED',
     datetime('now', '-1 day'), NULL, 'Esguince severo'),
    ('V-19888777', 7, 'Luis Alejandro', 'Quintero', 22, 'M', 5, 10, 'SYSTEM', 'DISCHARGED',
     datetime('now', '-5 days'), datetime('now', '-4 days'), 'Dolor de cabeza leve o moderado (cefalea tensional) sin otros signos'),
    ('V-16555999', 8, 'Sofia Isabel', 'Perez', 26, 'F', 3, 45, 'SYSTEM', 'ADMITTED',
     datetime('now', '-1 day'), NULL, 'Cólico abdominal severo / Dolor abdominal agudo e intenso'),
    ('V-23444111', 9, 'Santiago', 'Fernandez', 24, 'M', 5, 15, 'SYSTEM', 'ADMITTED',
     datetime('now', '-1 day'), NULL, 'Fiebre moderada (38°C - 38.9°C) sin otros síntomas'),
    ('V-13111111', 10, 'Victoria', 'Galindo', 80, 'F', 2, 70, 'SYSTEM', 'ADMITTED',
     datetime('now', '-3 days'), NULL, 'Dolor torácico moderado / Disnea de esfuerzo | Factores de riesgo: Edad Vulnerable (> 65 años)');

-- REGISTROS DE TRIAJE DE EJEMPLO (histórico para consultas y reportes)
INSERT INTO triage_records (cedula, center_id, triage_level, triage_score,
                            symptoms, ambulance_requested, status, created_at) VALUES
    ('V-20111222', 1, 2, 70, 'Dolor torácico moderado / Disnea de esfuerzo', 0, 'ADMITTED', datetime('now', '-1 day')),
    ('V-14222333', 1, 1, 85, 'Dolor torácico opresivo agudo (sospecha de SICA) / Disnea severa en reposo', 1, 'ADMITTED', datetime('now', '-2 days')),
    ('V-18555444', 1, 3, 55, 'Cólico abdominal severo / Dolor abdominal agudo e intenso', 0, 'DISCHARGED', datetime('now', '-4 days')),
    ('V-15666777', 2, 2, 65, 'Fractura expuesta o trauma con compromiso vascular', 1, 'ADMITTED', datetime('now', '-1 day')),
    ('V-12999888', 2, 3, 55, 'Cólico abdominal severo / Dolor abdominal agudo e intenso | Factores de riesgo: Embarazo o Postparto', 0, 'DISCHARGED', datetime('now', '-3 days')),
    ('V-17333444', 3, 2, 75, 'Dolor torácico opresivo agudo (sospecha de SICA) / Disnea severa en reposo | Factores de riesgo: Edad Vulnerable (> 65 años)', 1, 'ADMITTED', datetime('now', '-2 days')),
    ('V-21000555', 4, 4, 35, 'Esguince severo', 0, 'ADMITTED', datetime('now', '-1 day')),
    ('V-19888777', 7, 5, 10, 'Dolor de cabeza leve o moderado (cefalea tensional) sin otros signos', 0, 'DISCHARGED', datetime('now', '-5 days')),
    ('V-16555999', 8, 3, 45, 'Cólico abdominal severo / Dolor abdominal agudo e intenso', 0, 'ADMITTED', datetime('now', '-1 day')),
    ('V-23444111', 9, 5, 15, 'Fiebre moderada (38°C - 38.9°C) sin otros síntomas', 0, 'ADMITTED', datetime('now', '-1 day')),
    ('V-13111111', 10, 2, 70, 'Dolor torácico moderado / Disnea de esfuerzo | Factores de riesgo: Edad Vulnerable (> 65 años)', 1, 'REFERRED', datetime('now', '-3 days'));

-- Camas disponibles = capacidad total menos pacientes actualmente admitidos
UPDATE centers SET capacity = MAX(0, capacity - (
    SELECT COUNT(*) FROM patients p
    WHERE p.center_id = centers.center_id AND p.status = 'ADMITTED'
));
