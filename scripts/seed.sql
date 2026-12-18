-- Limpiar datos existentes (en orden por dependencias)
DELETE FROM triage_records;
DELETE FROM patients;
DELETE FROM users;
DELETE FROM centers;

-- Reiniciar contadores de AUTOINCREMENT para IDs deterministas
DELETE FROM sqlite_sequence WHERE name IN ('centers', 'users', 'triage_records');

-- ============================================================================
-- CENTROS DE SALUD Y AMBULATORIOS DE LA RED ASISTENCIAL DE MÉRIDA
-- (Catálogo completo de hospitales y ambulatorios mencionados en la documentación)
-- ============================================================================
INSERT INTO centers (name, type, max_level, capacity, location, latitude, longitude) VALUES
    ('IAHULA - Instituto Autónomo Hospital Universitario de Los Andes', 'Hospital Tipo IV', 1, 150, 'Av. 16 de Septiembre, Sector Campo de Oro, Parroquia Caracciolo Parra Pérez, Mérida', 8.5892, -71.1578),
    ('Hospital Sor Juana Inés de la Cruz (Maternidad)', 'Hospital Tipo III', 2, 60, 'Av. Urdaneta, esquina con Av. 5, Sector Glorias Patrias, Parroquia Domingo Peña, Mérida', 8.5925, -71.1460),
    ('Ambulatorio Urbano Tipo III El Llano', 'Ambulatorio Urbano Tipo III', 3, 25, 'Av. Los Próceres, Urb. Las Tapias, Sector El Llano, Parroquia Osuna Rodríguez, Mérida', 8.5880, -71.1610),
    ('Ambulatorio Urbano Tipo I San Jacinto (PUMM)', 'Ambulatorio Urbano Tipo I', 4, 5, 'Sector San Jacinto, Plaza Bolívar de San Jacinto, Parroquia Jacinto Plaza, Mérida', 8.5745, -71.1610),
    ('Ambulatorio Urbano Tipo I Arquidiócesano', 'Ambulatorio Urbano Tipo I', 4, 5, 'Sector Belén / Centro, Calle 17 entre Av. 2 y 3, Parroquia Arias, Mérida', 8.6015, -71.1410),
    ('Ambulatorio Urbano Tipo I La Carabobo', 'Ambulatorio Urbano Tipo I', 4, 5, 'Sector Cuenca del Chama, Barrio Carabobo, Parroquia Jacinto Plaza, Mérida', 8.5695, -71.1480),
    ('Hospital Dr. Tulio Carnevalli Salvatierra (IVSS)', 'Hospital Tipo III', 2, 80, 'Av. Las Américas, Sector Santa Bárbara, Parroquia Spinetti Dini, Mérida', 8.5975, -71.1620),
    ('Hospital San Juan de Dios', 'Hospital Tipo II', 2, 35, 'Av. Urdaneta con Calle 33, Parroquia El Llano, Mérida', 8.5898, -71.1495),
    ('Ambulatorio Urbano Tipo III Belén', 'Ambulatorio Urbano Tipo III', 3, 20, 'Sector Belén, Calle 18 entre Av. 2 y 3, Parroquia Arias, Mérida', 8.6020, -71.1415),
    ('Ambulatorio Urbano Tipo III Los Curos', 'Ambulatorio Urbano Tipo III', 3, 20, 'Urbanización Los Curos, Parte Media, Parroquia Osuna Rodríguez, Mérida', 8.5640, -71.1910),
    ('Ambulatorio Urbano Tipo III Los Sauzales', 'Ambulatorio Urbano Tipo III', 3, 20, 'Av. Los Próceres, Urb. Los Sauzales, Parroquia Spinetti Dini, Mérida', 8.6025, -71.1585),
    ('Ambulatorio Urbano Tipo III Venezuela', 'Ambulatorio Urbano Tipo III', 3, 20, 'Av. Humberto Tejera, Sector Campo de Oro, Mérida', 8.5865, -71.1555),
    ('Ambulatorio Urbano Tipo I Humboldt', 'Ambulatorio Urbano Tipo I', 4, 8, 'Urbanización Humboldt, Parroquia Mariano Picón Salas, Mérida', 8.6065, -71.1520),
    ('Ambulatorio Urbano Tipo I La Milagrosa', 'Ambulatorio Urbano Tipo I', 4, 6, 'Sector La Milagrosa, Av. Alberto Carnevali, Parroquia Milla, Mérida', 8.6135, -71.1445),
    ('Ambulatorio Urbano Tipo I Santa Elena', 'Ambulatorio Urbano Tipo I', 4, 6, 'Sector Santa Elena, Parroquia Domingo Peña, Mérida', 8.5855, -71.1465),
    ('Ambulatorio Urbano Tipo I La Mara', 'Ambulatorio Urbano Tipo I', 4, 6, 'Sector La Mara / Las Delias, Parroquia Antonio Spinetti Dini, Mérida', 8.5815, -71.1645),
    ('CAMIULA - Centro de Atención Médica Integral ULA', 'Centro Especial / Mixto', 3, 15, 'Av. Universidad, Sector Hoyada de Milla, Parroquia Milla, Mérida', 8.6105, -71.1395),
    ('Cruz Roja Venezolana - Seccional Mérida', 'Centro Especial / Mixto', 3, 15, 'Av. Bolívar con Calle 25, Centro de Mérida', 8.5955, -71.1440);

-- Datos operativos para el motor de enrutamiento (max_level es inverso a complejidad)
UPDATE centers SET
    nivel_complejidad = 5 - max_level,
    capacidad_total = capacity,
    cola_actual = 0;

UPDATE centers SET cola_actual = 4 WHERE center_id = 1;
UPDATE centers SET cola_actual = 3 WHERE center_id = 2;
UPDATE centers SET cola_actual = 2 WHERE center_id = 3;
UPDATE centers SET cola_actual = 1 WHERE center_id IN (4, 7, 9, 10, 17);

-- ============================================================================
-- USUARIOS INSTITUCIONALES (contraseñas con hash SHA-256)
--   'admin123' -> 240be518fabd2724ddb6f04eeb1da5967448d7e831c08c8fa822809f74c720a9
--   '123456'   -> 8d969eef6ecad3c29a3a629280e686cf0c3f5d5a86aff3ca12020c923adc6c92
-- ============================================================================
INSERT INTO users (username, password_hash, role, center_id) VALUES
    ('iahula_admin',         '240be518fabd2724ddb6f04eeb1da5967448d7e831c08c8fa822809f74c720a9', 'ADMIN', 1),
    ('sorjuana_admin',       '8d969eef6ecad3c29a3a629280e686cf0c3f5d5a86aff3ca12020c923adc6c92', 'ADMIN', 2),
    ('elllano_admin',        '8d969eef6ecad3c29a3a629280e686cf0c3f5d5a86aff3ca12020c923adc6c92', 'ADMIN', 3),
    ('sanjacinto_admin',     '8d969eef6ecad3c29a3a629280e686cf0c3f5d5a86aff3ca12020c923adc6c92', 'ADMIN', 4),
    ('arquidiocesano_admin', '8d969eef6ecad3c29a3a629280e686cf0c3f5d5a86aff3ca12020c923adc6c92', 'ADMIN', 5),
    ('lacarabobo_admin',     '8d969eef6ecad3c29a3a629280e686cf0c3f5d5a86aff3ca12020c923adc6c92', 'ADMIN', 6),
    ('ivss_admin',           '8d969eef6ecad3c29a3a629280e686cf0c3f5d5a86aff3ca12020c923adc6c92', 'ADMIN', 7),
    ('sanjuandedios_admin',  '8d969eef6ecad3c29a3a629280e686cf0c3f5d5a86aff3ca12020c923adc6c92', 'ADMIN', 8),
    ('belen_admin',          '8d969eef6ecad3c29a3a629280e686cf0c3f5d5a86aff3ca12020c923adc6c92', 'ADMIN', 9),
    ('loscuros_admin',       '8d969eef6ecad3c29a3a629280e686cf0c3f5d5a86aff3ca12020c923adc6c92', 'ADMIN', 10),
    ('lossauzales_admin',    '8d969eef6ecad3c29a3a629280e686cf0c3f5d5a86aff3ca12020c923adc6c92', 'ADMIN', 11),
    ('venezuela_admin',      '8d969eef6ecad3c29a3a629280e686cf0c3f5d5a86aff3ca12020c923adc6c92', 'ADMIN', 12),
    ('humboldt_admin',       '8d969eef6ecad3c29a3a629280e686cf0c3f5d5a86aff3ca12020c923adc6c92', 'ADMIN', 13),
    ('lamilagrosa_admin',    '8d969eef6ecad3c29a3a629280e686cf0c3f5d5a86aff3ca12020c923adc6c92', 'ADMIN', 14),
    ('santaelena_admin',     '8d969eef6ecad3c29a3a629280e686cf0c3f5d5a86aff3ca12020c923adc6c92', 'ADMIN', 15),
    ('lamara_admin',         '8d969eef6ecad3c29a3a629280e686cf0c3f5d5a86aff3ca12020c923adc6c92', 'ADMIN', 16),
    ('camiula_admin',        '8d969eef6ecad3c29a3a629280e686cf0c3f5d5a86aff3ca12020c923adc6c92', 'ADMIN', 17),
    ('cruzroja_admin',       '8d969eef6ecad3c29a3a629280e686cf0c3f5d5a86aff3ca12020c923adc6c92', 'ADMIN', 18);

-- ============================================================================
-- PACIENTES PRECARGADOS (ADMITIDOS Y HISTÓRICO DE TENDENCIAS)
-- ============================================================================
INSERT INTO patients (cedula, center_id, first_name, last_name, age, sex, triage_level, triage_score, source, status, admission_date, discharge_date, symptoms) VALUES
    -- IAHULA (center_id = 1): 4 admitidos + 6 egresados recientes para tendencias
    ('V-14203811', 1, 'Carlos',    'Mendoza',   68, 'M', 1, 80, 'SYSTEM', 'ADMITTED',   datetime('now', '-2 hours'), NULL, 'Dolor torácico opresivo agudo (sospecha de SICA) / Disnea severa en reposo'),
    ('V-26419022', 1, 'Valeria',   'Quintero',  29, 'F', 1, 80, 'SYSTEM', 'ADMITTED',   datetime('now', '-4 hours'), NULL, 'Anafilaxia / Reacción alérgica severa con edema de glotis o disnea'),
    ('V-18902341', 1, 'José',      'Rondón',    54, 'M', 2, 70, 'SYSTEM', 'ADMITTED',   datetime('now', '-6 hours'), NULL, 'Fractura expuesta o trauma con compromiso vascular'),
    ('V-22114509', 1, 'Mariana',   'Paredes',   34, 'F', 3, 45, 'MANUAL', 'ADMITTED',   datetime('now', '-1 day'),   NULL, 'Cólico abdominal severo / Dolor abdominal agudo e intenso'),
    ('V-11540982', 1, 'Rafael',    'Dávila',    72, 'M', 1, 85, 'SYSTEM', 'DISCHARGED', datetime('now', '-1 day'),   datetime('now', '-12 hours'), 'Hemorragia masiva / Inestabilidad hemodinámica'),
    ('V-24871230', 1, 'Sofía',     'Alarcón',   25, 'F', 2, 65, 'SYSTEM', 'DISCHARGED', datetime('now', '-2 days'),  datetime('now', '-1 day'),    'Dolor torácico opresivo agudo (sospecha de SICA) / Disnea severa en reposo'),
    ('V-19345108', 1, 'Luis',      'Becerra',   41, 'M', 3, 50, 'SYSTEM', 'DISCHARGED', datetime('now', '-3 days'),  datetime('now', '-2 days'),   'Herida infectada extensa con celulitis o respuesta inflamatoria'),
    ('V-16782340', 1, 'Elena',     'Uzcátegui', 38, 'F', 4, 25, 'MANUAL', 'DISCHARGED', datetime('now', '-4 days'),  datetime('now', '-3 days'),   'Fiebre alta (>= 39°C) o dolor abdominal moderado'),
    ('V-27901455', 1, 'Gabriel',   'Sánchez',   21, 'M', 2, 65, 'SYSTEM', 'DISCHARGED', datetime('now', '-5 days'),  datetime('now', '-4 days'),   'Fractura expuesta o trauma con compromiso vascular'),
    ('V-15432890', 1, 'Carmen',    'Peña',      66, 'F', 3, 60, 'SYSTEM', 'DISCHARGED', datetime('now', '-6 days'),  datetime('now', '-5 days'),   'Dolor torácico moderado / Disnea de esfuerzo'),

    -- Hospital Sor Juana Inés de la Cruz (center_id = 2): 2 admitidos + 3 egresados
    ('V-25109443', 2, 'Daniela',   'Escalante', 27, 'F', 2, 75, 'SYSTEM', 'ADMITTED',   datetime('now', '-3 hours'), NULL, 'Dolor torácico opresivo agudo (sospecha de SICA) / Disnea severa en reposo'),
    ('V-28334112', 2, 'Camila',    'Rojas',     23, 'F', 3, 55, 'SYSTEM', 'ADMITTED',   datetime('now', '-5 hours'), NULL, 'Hemorragia activa profusa'),
    ('V-21908761', 2, 'Paola',     'Nava',      31, 'F', 3, 55, 'SYSTEM', 'DISCHARGED', datetime('now', '-1 day'),   datetime('now', '-6 hours'),  'Cólico abdominal severo / Dolor abdominal agudo e intenso'),
    ('V-23445190', 2, 'Andrea',    'Villarreal',35, 'F', 4, 35, 'SYSTEM', 'DISCHARGED', datetime('now', '-3 days'),  datetime('now', '-2 days'),   'Fiebre alta (>= 39°C) o dolor abdominal moderado'),
    ('V-19882104', 2, 'Beatriz',   'Contreras', 42, 'F', 2, 65, 'MANUAL', 'DISCHARGED', datetime('now', '-5 days'),  datetime('now', '-4 days'),   'Dolor torácico opresivo agudo (sospecha de SICA)'),

    -- Ambulatorio Urbano Tipo III El Llano (center_id = 3): 2 admitidos + 2 egresados
    ('V-24112233', 3, 'Diego',     'Zambrano',  33, 'M', 3, 45, 'SYSTEM', 'ADMITTED',   datetime('now', '-2 hours'), NULL, 'Hueso roto (fractura cerrada) / Deformidad articular'),
    ('V-27112244', 3, 'Lucía',     'Márquez',   22, 'F', 4, 25, 'SYSTEM', 'ADMITTED',   datetime('now', '-6 hours'), NULL, 'Migraña intensa con fotofobia o vómitos persistentes'),
    ('V-17654321', 3, 'Andrés',    'Carrillo',  47, 'M', 3, 45, 'SYSTEM', 'DISCHARGED', datetime('now', '-2 days'),  datetime('now', '-1 day'),    'Herida infectada extensa con celulitis o respuesta inflamatoria'),
    ('V-29556677', 3, 'Isabella',  'Torres',    19, 'F', 5, 10, 'SYSTEM', 'DISCHARGED', datetime('now', '-4 days'),  datetime('now', '-3 days'),   'Cefalea tensional leve'),

    -- Ambulatorios Tipo I, IVSS, San Juan de Dios, Belén, Los Curos, CAMIULA y Cruz Roja
    ('V-20118899', 4, 'Mateo',     'Gutiérrez', 28, 'M', 4, 25, 'SYSTEM', 'ADMITTED',   datetime('now', '-3 hours'), NULL, 'Herida con supuración o signos de infección localizada'),
    ('V-26337744', 5, 'Patricia',  'Morales',   36, 'F', 5, 15, 'SYSTEM', 'ADMITTED',   datetime('now', '-4 hours'), NULL, 'Fiebre moderada (38°C - 38.9°C) sin otros síntomas'),
    ('V-18449900', 6, 'Ricardo',   'Pineda',    45, 'M', 4, 25, 'MANUAL', 'ADMITTED',   datetime('now', '-5 hours'), NULL, 'Laceración moderada que requiere sutura / Sangrado controlado'),
    ('V-13998877', 7, 'Héctor',    'Salcedo',   67, 'M', 2, 70, 'SYSTEM', 'ADMITTED',   datetime('now', '-1 hour'),  NULL, 'Dolor torácico moderado / Disnea de esfuerzo'),
    ('V-25991122', 8, 'Fernanda',  'Vera',      30, 'F', 3, 45, 'SYSTEM', 'ADMITTED',   datetime('now', '-4 hours'), NULL, 'Reacción alérgica moderada (hinchazón facial/labios sin compromiso respiratorio)'),
    ('V-22665544', 9, 'Alejandro', 'Chacón',    24, 'M', 3, 45, 'SYSTEM', 'ADMITTED',   datetime('now', '-2 hours'), NULL, 'Hueso roto (fractura cerrada) / Deformidad articular'),
    ('V-27889911', 10, 'Natalia',  'Guerrero',  20, 'F', 4, 25, 'SYSTEM', 'ADMITTED',   datetime('now', '-3 hours'), NULL, 'Torcedura grave / Esguince severo con incapacidad funcional'),
    ('V-24776655', 17, 'Sebastián','Vivas',     22, 'M', 3, 45, 'SYSTEM', 'ADMITTED',   datetime('now', '-2 hours'), NULL, 'Cólico abdominal severo / Dolor abdominal agudo e intenso'),
    ('V-21334455', 18, 'Mónica',   'Díaz',      39, 'F', 4, 25, 'SYSTEM', 'ADMITTED',   datetime('now', '-5 hours'), NULL, 'Afección en piel (brote, urticaria, sospecha de intoxicación/alergia sin disnea)');

-- Registros históricos de triaje asociados a cada paciente precargado
INSERT INTO triage_records (cedula, center_id, triage_level, triage_score, symptoms, ambulance_requested, status, created_at)
SELECT
    cedula,
    center_id,
    triage_level,
    triage_score,
    COALESCE(symptoms, ''),
    CASE WHEN triage_level <= 2 THEN 1 ELSE 0 END,
    status,
    admission_date
FROM patients;

-- Actualizar camas disponibles descontando los pacientes actualmente en estado ADMITTED
UPDATE centers
SET capacity = MAX(0, capacidad_total - (
    SELECT COUNT(*)
    FROM patients
    WHERE patients.center_id = centers.center_id
      AND patients.status = 'ADMITTED'
));
