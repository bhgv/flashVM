/* Copyright (c) 2026 bhgv
 * EN: Verify exact geometry entities and references through STEPcode read/write.
 * RU: Проверить точные геометрические сущности и ссылки при чтении/записи STEPcode.
 */
#include "cleditor/STEPfile.h"
#include "clstepcore/Registry.h"
#include "clstepcore/STEPattribute.h"
#include "clstepcore/sdaiApplication_instance.h"
#include "fvm_stepcode/profiles.hpp"

#include <cstdlib>
#include <fstream>
#include <iostream>
#include <map>
#include <sstream>
#include <string>


/* EN: Write a minimal original geometry fixture for the selected schema.
 * filename is an authorized build-directory path; return true on success.
 * RU: Записать минимальную оригинальную фикстуру для выбранной схемы.
 * filename — разрешённый путь в каталоге сборки; true при успехе.
 */
static bool write_fixture(const char *filename)
{
    std::ofstream out(filename, std::ios::binary);
    out << "ISO-10303-21;\nHEADER;\n"
        "FILE_DESCRIPTION(('ModelIO geometry test'),'2;1');\n"
        "FILE_NAME('modelio.stp','2026-12-28T00:00:00',('bhgv'),('bhgv'),"
        "'modelio','STEPcode','');\nFILE_SCHEMA(('" FVM_SC_SCHEMA_NAME "'));\n"
        "ENDSEC;\nDATA;\n"
        "#1=CARTESIAN_POINT('origin',(0.,0.,0.));\n"
        "#2=DIRECTION('axis',(0.,0.,1.));\n"
        "#3=DIRECTION('x',(1.,0.,0.));\n"
        "#4=AXIS2_PLACEMENT_3D('placement',#1,#2,#3);\n"
        "#5=CYLINDRICAL_SURFACE('cylinder',#4,25.);\n"
        "#6=CARTESIAN_POINT('px',(1.,0.,0.));\n"
        "#7=CARTESIAN_POINT('py',(0.,1.,0.));\n"
        "#8=CARTESIAN_POINT('pz',(0.,0.,1.));\n"
        "#9=POLY_LOOP('',(#1,#7,#6));\n"
        "#10=FACE_OUTER_BOUND('',#9,.T.);\n"
        "#11=FACE('',(#10));\n"
        "#12=POLY_LOOP('',(#1,#6,#8));\n"
        "#13=FACE_OUTER_BOUND('',#12,.T.);\n"
        "#14=FACE('',(#13));\n"
        "#15=POLY_LOOP('',(#1,#8,#7));\n"
        "#16=FACE_OUTER_BOUND('',#15,.T.);\n"
        "#17=FACE('',(#16));\n"
        "#18=POLY_LOOP('',(#6,#7,#8));\n"
        "#19=FACE_OUTER_BOUND('',#18,.T.);\n"
        "#20=FACE('',(#19));\n"
        "#21=CLOSED_SHELL('',(#11,#14,#17,#20));\n"
        "#22=FACETED_BREP('tetrahedron',#21);\n"
        "ENDSEC;\nEND-ISO-10303-21;\n";
    out.close();
    return out.good();
}


/* EN: Find an entity by original file ID, returning a borrowed instance.
 * RU: Найти сущность по исходному ID; указатель заимствован из instances.
 */
static SDAI_Application_instance *find_id(InstMgr &instances, int id)
{
    for (int i = 0; i < instances.InstanceCount(); ++i) {
        SDAI_Application_instance *entity = instances.GetApplication_instance(i);
        if (entity != NULL && entity->StepFileId() == id) {
            return entity;
        }
    }
    return NULL;
}


/* EN: Normalize ASCII schema identifiers for case-independent comparisons.
 * RU: Нормализовать ASCII-идентификаторы схемы для сравнения без регистра.
 */
static std::string lower(const char *text)
{
    std::string result(text);
    for (size_t i = 0; i < result.size(); ++i) {
        if (result[i] >= 'A' && result[i] <= 'Z') {
            result[i] = static_cast<char>(result[i] - 'A' + 'a');
        }
    }
    return result;
}


/* EN: Return the text value of named attribute from a borrowed instance.
 * The caller borrows the instance and owns the returned string.
 * RU: Вернуть строковое значение именованного атрибута заимствованной сущности.
 * Сущность заимствована; строка принадлежит вызывающему коду.
 */
static std::string attribute(SDAI_Application_instance &entity, const char *name)
{
    entity.ResetAttributes();
    for (STEPattribute *attr = entity.NextAttribute(); attr != NULL;
            attr = entity.NextAttribute()) {
        if (lower(attr->Name()) == name) {
            return attr->asStr();
        }
    }
    return std::string();
}


/* EN: Verify the linked placement, exact radius and faceted topology.
 * RU: Проверить систему координат, точный радиус и фасеточную топологию.
 */
static bool check_geometry(InstMgr &instances)
{
    if (instances.InstanceCount() != 22 || find_id(instances, 1) == NULL ||
        find_id(instances, 2) == NULL || find_id(instances, 3) == NULL) {
        return false;
    }
    SDAI_Application_instance *placement = find_id(instances, 4);
    SDAI_Application_instance *cylinder = find_id(instances, 5);
    SDAI_Application_instance *shell = find_id(instances, 21);
    SDAI_Application_instance *brep = find_id(instances, 22);
    if (placement == NULL || cylinder == NULL || shell == NULL || brep == NULL ||
        lower(placement->EntityName()) != "axis2_placement_3d" ||
        lower(cylinder->EntityName()) != "cylindrical_surface" ||
        attribute(*placement, "location") != "#1" ||
        attribute(*placement, "axis") != "#2" ||
        attribute(*placement, "ref_direction") != "#3" ||
        attribute(*cylinder, "position") != "#4" ||
        lower(brep->EntityName()) != "faceted_brep" ||
        attribute(*brep, "outer") != "#21" ||
        lower(shell->EntityName()) != "closed_shell" ||
        attribute(*shell, "cfs_faces") != "(#11,#14,#17,#20)") {
        return false;
    }
    std::string value = attribute(*cylinder, "radius");
    char *end = NULL;
    return std::strtod(value.c_str(), &end) == 25.0 &&
        end != value.c_str() && *end == '\0';
}


/* EN: Read an exchange into the borrowed STEPfile, reject all warnings and
 * check the actual entity graph. filename must be a readable local file.
 * RU: Прочитать файл обмена в STEPfile, не допуская предупреждений, и проверить
 * действительный граф сущностей. filename — доступный локальный файл.
 */
static bool read_fixture(STEPfile &file, InstMgr &instances, const char *filename)
{
    Severity status = file.ReadExchangeFile(filename);
    if (status != SEVERITY_NULL || file.Error().severity() != SEVERITY_NULL ||
        file.ErrorCount() != 0 || file.WarningCount() != 0) {
        file.Error().PrintContents(std::cerr);
        return false;
    }
    if (!check_geometry(instances)) {
        std::cerr << "STEP geometry graph mismatch: " << filename << '\n';
        return false;
    }
    return true;
}


/* EN: Capture canonical STEP records by instance ID, so a change in any
 * loaded entity/value/reference (including topology) fails the roundtrip.
 * RU: Снять канонические записи STEP по ID; изменение любой загруженной
 * сущности/значения/ссылки, включая топологию, нарушает проверку.
 */
static std::map<int, std::string> records(InstMgr &instances)
{
    std::map<int, std::string> result;
    for (int i = 0; i < instances.InstanceCount(); ++i) {
        SDAI_Application_instance *entity = instances.GetApplication_instance(i);
        std::string record;
        entity->STEPwrite(record, FVM_SC_SCHEMA_NAME);
        result[entity->StepFileId()] = record;
    }
    return result;
}


/* EN: Write the loaded geometry and topology, then read the output again and verify
 * semantic equivalence. Diagnostic exit status is nonzero on any failure.
 * RU: Записать загруженную геометрию и топологию, перечитать и проверить семантическое
 * равенство. Ненулевой код при любой ошибке.
 */
int main()
{
    const char *input = "modelio-input.stp";
    const char *output = "modelio-output.stp";
    if (!write_fixture(input)) {
        std::cerr << "Cannot write STEP fixture\n";
        return 1;
    }
    Registry registry(FVM_SC_SCHEMA_INIT);
    InstMgr instances;
    STEPfile file(registry, instances, "", true);
    if (!read_fixture(file, instances, input)) {
        return 2;
    }
    const std::map<int, std::string> before = records(instances);
    std::ofstream encoded(output, std::ios::binary);
    Severity status = file.WriteExchangeFile(encoded, 1);
    encoded.close();
    if (status != SEVERITY_NULL || !encoded.good()) {
        std::cerr << "STEP write failed\n";
        file.Error().PrintContents(std::cerr);
        return 3;
    }
    instances.DeleteInstances();
    if (!read_fixture(file, instances, output) || before != records(instances)) {
        return 4;
    }
    std::cout << "PASS STEPcode " << FVM_SC_SCHEMA_NAME
        << ": cylinder and tetrahedron B-rep records preserved through exchange\n";
    return 0;
}
