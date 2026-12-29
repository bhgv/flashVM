/* Copyright (c) 2026 bhgv
 * [GC:] EN: Capture one graph with its exact object identities and resource policy.
 * RU: Снять граф с сохранением идентичностей объектов и правил ресурсов.
 */


/* [GC:] EN: Capture value from context c using reader for selected live
 * slots and resource policy. The returned graph owns its bytes and identities.
 * RU: Снять value из c с политикой ресурсов и живых слотов reader.
 * Полученный граф владеет данными и таблицей идентичностей. */
Graph capture(FVM_Context *c, const FVM_Value &value, const FVM_GraphSlotReader *reader = NULL,
              FVM_ExecutionWorkScope *probe = NULL)
{

    /* Initialization / Инициализация локального состояния. */
    Graph graph;
    fvm_detail::vector<FVM_Object *> seen;
    fvm_detail::vector<FVM_Object *> detached;
    fvm_detail::map<size_t, bool> worker_fields;
    size_t entries = 0, budget = 32;
    graph.value = capture_data(c, value, reader, seen, budget);
    for (size_t i = 0; i < seen.size(); ++i)
    {
        if (probe)
        {
            const FVM_Result step = probe->step();
            require(step == FVM_OK, step);
        }
        FVM_Object *src = seen[i];
        if (reader && reader->arrays && reader->arrays->capture_class(*src, i))
        {
            /* [GC:] EN: Keep the Class only in private launch metadata. The graph still owns one record.
             * RU: Хранить Class только в закрытых данных запуска. В графе остаётся одна запись. */
            charge(budget, 40 + sizeof(fvm_avm2::WorkerScope));
            Object marker;
            marker.kind = FVM_RESOURCE_OBJECT;
            graph.objects.push_back(marker);
            continue;
        }
        size_t method = 0;
        size_t method_plan = 0;
        FVM_Object *receiver = reader && reader->arrays && src->resource_kind == FVM_RESOURCE_AVM2_FUNCTION ?
            reader->arrays->method_receiver(*src, method, method_plan) : 0;
        if (receiver)
        {
            const size_t receiver_id = identify(c, receiver, seen);
            if (reader->arrays->methods)
            {
                const fvm_avm2::WorkerMethodBinding binding = {i, receiver_id, method, method_plan};
                reader->arrays->methods->push_back(binding);
            }
            charge(budget, 40 + sizeof(fvm_avm2::WorkerMethodBinding));
            Object marker;
            marker.kind = FVM_RESOURCE_PLAIN_OBJECT;
            graph.objects.push_back(marker);
            continue;
        }
        bool authored_instance = false;
        if (reader && reader->arrays &&
            ((src->resource_kind == FVM_RESOURCE_ARRAY && src->resource) ||
             src->resource_kind == FVM_RESOURCE_AVM2_INSTANCE))
        {
            FVM_Object *fields = 0;
            size_t klass = 0;
            size_t plan = 0;
            const FVM_Result result = reader->arrays->describe(*src, fields, klass, plan);
            require(result == FVM_OK, result);
            const size_t field_id = fields == src ? i : identify(c, fields, seen);
            worker_fields[field_id] = true;
            for (FVM_Object *inherited = fvm_avm2::inherited_instance_storage(*fields); inherited;
                 inherited = fvm_avm2::inherited_instance_storage(*inherited))
            {
                worker_fields[identify(c, inherited, seen)] = true;
            }
            if (reader->arrays->bindings)
            {
                const fvm_avm2::WorkerInstanceBinding binding = {i, field_id, klass, plan};
                reader->arrays->bindings->push_back(binding);
            }
            charge(budget, sizeof(fvm_avm2::WorkerInstanceBinding));
            authored_instance = true;
        }
        charge(budget, 40);
        Object dst;
        const bool remote_function = fvm_function_is_proxy(src) ||
            (fvm_function_transfer_enabled(c) && (src->resource_kind == FVM_RESOURCE_NATIVE_FUNCTION ||
                                                  src->resource_kind == FVM_RESOURCE_SCRIPT_FUNCTION));
        const bool resource = src->resource_kind == FVM_RESOURCE_CHANNEL || src->resource_kind == FVM_RESOURCE_MUTEX;
        if (probe && reader && reader->arrays && reader->arrays->discovered && (remote_function || resource))
        {
            // EN: Visit explicit arguments without exporting capability leases in the dry run.
            // RU: Обойти явные аргументы без выдачи аренд при предварительной проверке.
            graph.objects.push_back(dst);
            continue;
        }
        if (probe && (!reader || !reader->arrays || !reader->arrays->discovered))
        {
            /* [GC:] Implicit slots admit detached data and cell references.
             * RU: Неявные слоты допускают копируемые данные и ссылки на ячейки. */
            require(!remote_function && !resource && src->resource_kind != FVM_RESOURCE_MOVIECLIP,
                FVM_UNSUPPORTED);
        }
        if (src->resource_kind == FVM_RESOURCE_VARIABLE_REF)
        {
            require((!reader || !reader->data_only) && src->watchers.empty(), FVM_UNSUPPORTED);
            if (reader && reader->arrays)
            {
                const FVM_Result result = reader->arrays->validate_ref(*src);
                require(result == FVM_OK, result);
            }
            dst.kind = FVM_GRAPH_WORKER_REF;
            dst.state.type = FVM_VALUE_NUMBER;
            graph.objects.push_back(dst);
            continue;
        }
        if (reader && reader->data_only)
        {
            require(!remote_function && !resource, FVM_UNSUPPORTED);
        }
        if (remote_function)
        {
            dst.kind = FVM_GRAPH_REMOTE_FUNCTION;
            dst.state.type = FVM_VALUE_STRING;
            FVM_Result result = fvm_function_capability_export(c, src, dst.state.string);
            require(result == FVM_OK, result);
            charge(budget, dst.state.string.size());
            graph.objects.push_back(dst);
            continue;
        }
        if (resource)
        {
            require(src->watchers.empty(), FVM_UNSUPPORTED);
            FVM_Result result;
            if (fvm_transfer_uses_local_resource(c, src))
            {
                unsigned long token = 0;
                result = fvm_transfer_capture_resource(c, src, &token);
                dst.kind = FVM_GRAPH_LOCAL_CAPABILITY_BASE + (unsigned long)src->resource_kind;
                dst.state.type = FVM_VALUE_NUMBER;
                dst.state.number = (double)token;
            }
            else
            {
                result = fvm_capability_export(c, src, dst.state.string);
                dst.kind = FVM_GRAPH_REMOTE_CAPABILITY_BASE + (unsigned long)src->resource_kind;
                dst.state.type = FVM_VALUE_STRING;
            }
            require(result == FVM_OK, result);
            graph.objects.push_back(dst);
            continue;
        }
        /* Video stores transferable packets and pixels in its graph. Rebuild only the native decode history. */
        const bool transferable_resource = src->resource_kind == FVM_RESOURCE_TEXT_FIELD ||
            src->resource_kind == FVM_RESOURCE_BITMAP_DATA ||
            src->resource_kind == FVM_RESOURCE_AVM2_BYTE_ARRAY || src->resource_kind == FVM_RESOURCE_AVM2_REGEXP ||
            fvm_movieclip_has_video_decoder(src);
        dst.kind = authored_instance && src->resource_kind == FVM_RESOURCE_AVM2_INSTANCE ?
            FVM_RESOURCE_PLAIN_OBJECT : (unsigned long)src->resource_kind;
        /* EN: A native command table transfers its stored commands. The derived hull is owner-local.
         * RU: Нативная таблица передаёт команды. Производные границы остаются у владельца. */
        require(src->resource_kind >= 0 && known_kind(dst.kind) &&
                    ((!src->resource && !src->release_resource) || transferable_resource ||
                     (authored_instance && src->resource_kind == FVM_RESOURCE_ARRAY) ||
                     fvm_movieclip_path::retained_hull(*src)) &&
                    !src->callable.callback,
                FVM_UNSUPPORTED);
        dst.invocable =
            capture_callback(c,
                             src->invocable.callback,
                             src->invocable.userdata,
                             /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
                             src->invocable.root,
                             seen,
                             budget);
        dst.constructable =
            capture_callback(c,
                             src->constructable.callback,
                             src->constructable.userdata,
                             /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
                             src->constructable.root,
                             seen,
                             budget);
        for (fvm_detail::map<fvm_detail::string, FVM_Object *>::iterator method = src->method_values.begin();
             method != src->method_values.end();
             ++method)
        {
            FVM_Value v;
            fvm_value_undefined(&v);
            v.type = FVM_VALUE_OBJECT;
            v.object = method->second;
            dst.method_values[method->first] = capture_value(c, v, seen, budget);
            charge(budget, method->first.size() + 12);
            ++entries;
            require(entries <= max_entries, FVM_UNSUPPORTED);
        }
        for (fvm_detail::map<fvm_detail::string, FVM_Object *>::iterator watcher = src->watchers.begin();
             watcher != src->watchers.end();
             ++watcher)
        {
            FVM_Value descriptor;
            fvm_value_undefined(&descriptor);
            descriptor.type = FVM_VALUE_OBJECT;
            descriptor.object = watcher->second;
            dst.watchers[watcher->first] = capture_value(c, descriptor, seen, budget);
            charge(budget, watcher->first.size() + 12);
            require(++entries <= max_entries, FVM_UNSUPPORTED);
        }
        dst.attributes = src->attributes;
        for (fvm_detail::map<fvm_detail::string, unsigned int>::iterator flag = dst.attributes.begin();
             flag != dst.attributes.end();
             ++flag)
        {
            require(valid_attributes(dst.kind, flag->first, flag->second, src->properties, src->indexed));
            charge(budget, flag->first.size() + 12);
            ++entries;
            require(entries <= max_entries, FVM_UNSUPPORTED);
        }
        if (dst.kind == FVM_RESOURCE_BITMAP_DATA)
        {
            FVM_Result result = fvm_bitmap_snapshot(src, dst.state.string);
            require(result == FVM_OK, result);
            dst.state.type = FVM_VALUE_STRING;
            charge(budget, dst.state.string.size());
        }
        if (dst.kind == FVM_RESOURCE_AVM2_BYTE_ARRAY)
        {
            const FVM_Result result = fvm_avm2::byte_array_snapshot(*src, budget, dst.state.string);
            require(result == FVM_OK, result);
            charge(budget, dst.state.string.size());
            dst.state.type = FVM_VALUE_STRING;
        }
        if (dst.kind == FVM_RESOURCE_TEXT_FIELD)
        {
            charge(budget, fvm_textfield_snapshot_size(src));
            FVM_Result result = fvm_textfield_snapshot(src, dst.text);
            require(result == FVM_OK, result);
        }
        if (dst.kind == FVM_RESOURCE_BOOLEAN || dst.kind == FVM_RESOURCE_NUMBER || dst.kind == FVM_RESOURCE_STRING ||
            dst.kind == FVM_RESOURCE_ARRAY || dst.kind == FVM_RESOURCE_DATE || dst.kind == FVM_RESOURCE_SUPER ||
            dst.kind == FVM_RESOURCE_WITH_SCOPE || dst.kind == FVM_RESOURCE_SCRIPT_FUNCTION ||
            dst.kind == FVM_RESOURCE_MOVIECLIP || dst.kind == FVM_RESOURCE_COLOR_TRANSFORM ||
            dst.kind == FVM_RESOURCE_TRANSFORM ||
            (dst.kind == FVM_RESOURCE_COLOR_MATRIX_FILTER || dst.kind == FVM_RESOURCE_BLUR_FILTER ||
             dst.kind == FVM_RESOURCE_CONVOLUTION_FILTER))
        {
            require(src->resource_result_valid &&
                        (dst.kind == FVM_RESOURCE_ARRAY ||
                         src->resource_result.type ==
                             (dst.kind == FVM_RESOURCE_BOOLEAN  ? FVM_VALUE_BOOLEAN
                              : dst.kind == FVM_RESOURCE_STRING ? FVM_VALUE_STRING
                              : (dst.kind == FVM_RESOURCE_SCRIPT_FUNCTION || dst.kind == FVM_RESOURCE_SUPER ||
                                 dst.kind == FVM_RESOURCE_WITH_SCOPE || dst.kind == FVM_RESOURCE_MOVIECLIP ||
                                 dst.kind == FVM_RESOURCE_COLOR_TRANSFORM || dst.kind == FVM_RESOURCE_TRANSFORM ||
                                 (dst.kind == FVM_RESOURCE_COLOR_MATRIX_FILTER ||
                                  dst.kind == FVM_RESOURCE_BLUR_FILTER || dst.kind == FVM_RESOURCE_CONVOLUTION_FILTER))
                                  ? FVM_VALUE_OBJECT
                                  : FVM_VALUE_NUMBER)),
                    FVM_UNSUPPORTED);
            if (dst.kind == FVM_RESOURCE_COLOR_TRANSFORM)
            {
                double native_channels[8];
                /* [GC:] Reject malformed private color storage before capturing its owned graph. */
                require(fvm_color_transform_values(c, src, native_channels), FVM_UNSUPPORTED);
            }
            if (dst.kind == FVM_RESOURCE_COLOR_MATRIX_FILTER)
            {
                double coefficients[20];
                /* [GC:] Reject invalid private filter storage before capturing its managed edge. */
                require(fvm_filter_matrix(c, src, coefficients), FVM_UNSUPPORTED);
            }
            if (dst.kind == FVM_RESOURCE_BLUR_FILTER)
            {
                FVM_Convolution convolution;
                /* [GC:] Reject malformed convolution data before capturing its managed private
                 * edge. */
                require(fvm_convolution_values(c, src, convolution), FVM_UNSUPPORTED);
            }
            if (dst.kind == FVM_RESOURCE_CONVOLUTION_FILTER)
            {
                double options[3];
                /* [GC:] Reject malformed private blur data before capturing its owned graph. */
                require(fvm_blur_values(c, src, options), FVM_UNSUPPORTED);
            }
            if (reader && reader->detached_code && dst.kind == FVM_RESOURCE_SCRIPT_FUNCTION)
            {
                const fvm_detail::map<fvm_detail::string, FVM_Value>::const_iterator names =
                    src->properties.find("__asincCaptures");
                if (names != src->properties.end() && names->second.type == FVM_VALUE_STRING &&
                    fvm_string_size(names->second) == 0)
                {
                    detached.push_back(src->resource_result.object);
                }
            }
            dst.state = capture_value(c, src->resource_result, seen, budget);
        }
        else if (dst.kind == FVM_RESOURCE_AVM2_REGEXP)
        {
            const FVM_Result result = fvm_avm2::capture_regexp(*src, dst.state.string);
            require(result == FVM_OK, result);
            charge(budget, dst.state.string.size());
            dst.state.type = FVM_VALUE_STRING;
        }
        else if (dst.kind == FVM_RESOURCE_MATH_NAMESPACE)
        {
            dst.state.type = FVM_VALUE_NUMBER;
            dst.state.number = c->random_state;
        }
        else
        {
            require(!src->resource_result_valid || worker_fields.find(i) != worker_fields.end(), FVM_UNSUPPORTED);
        }
        dst.prototype = identify(c, src->prototype, seen);
        dst.metatable = identify(c, src->metatable, seen);
        dst.interfaces_are_prototypes = src->interfaces_are_prototypes;
        /* [GC:] Capture interface edges with the same identity map as other object references. */
        for (size_t j = 0; j < src->implemented_interfaces.size(); ++j)
        {
            dst.implemented_interfaces.push_back(identify(c, src->implemented_interfaces[j], seen));
        }
        size_t count = src->properties.size() + src->indexed.size() + src->methods.size() + src->metamethods.size() +
                       src->accessors.size() + src->implemented_interfaces.size();
        require(count <= max_entries - entries, FVM_UNSUPPORTED);
        entries += count;
        if (probe)
        {
            for (size_t j = 0; j < count; ++j)
            {
                require(probe->step() == FVM_OK, FVM_ERROR);
            }
        }
        charge(budget, count * 4);
        for (fvm_detail::map<fvm_detail::string, FVM_Value>::iterator p = src->properties.begin();
             p != src->properties.end();
             ++p)
        {
            charge(budget, p->first.size());
        }
        for (fvm_detail::map<fvm_detail::string, FVM_NativeEntry>::iterator p = src->methods.begin();
             p != src->methods.end();
             ++p)
        {
            charge(budget, p->first.size());
        }
        for (fvm_detail::map<fvm_detail::string, FVM_NativeEntry>::iterator p = src->metamethods.begin();
             p != src->metamethods.end();
             ++p)
        {
            charge(budget, p->first.size());
        }
        for (fvm_detail::map<fvm_detail::string, FVM_AccessorEntry>::iterator p = src->accessors.begin();
             p != src->accessors.end();
             ++p)
        {
            charge(budget, p->first.size());
        }
        const bool detached_descriptor = std::find(detached.begin(), detached.end(), src) != detached.end();
        for (fvm_detail::map<fvm_detail::string, FVM_Value>::iterator p = src->properties.begin();
             p != src->properties.end();
             ++p)
        {
            if (detached_descriptor && p->first == "base_clip")
            {
                /* [GC:] A stateless helper runs against the worker's own AVM1 context. */
                dst.properties[p->first].type = FVM_VALUE_NULL;
            }
            else
            {
                dst.properties[p->first] = capture_data(c, p->second, reader, seen, budget);
            }
        }
        for (fvm_detail::map<unsigned long, FVM_Value>::iterator p = src->indexed.begin(); p != src->indexed.end(); ++p)
        {
            require(p->first <= 0xffffffffUL, FVM_UNSUPPORTED);
            FVM_Value value = project_index(c, p->second, reader);
            dst.indexed[p->first] = capture_data(c, value, reader, seen, budget);
        }
        for (fvm_detail::map<fvm_detail::string, FVM_NativeEntry>::iterator p = src->methods.begin();
             p != src->methods.end();
             ++p)
        /* [GC:] Граница блока, управляющего жизненным циклом объектов или корней. */
        { /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
            require(
                /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
                !p->second.collector_entry ||
                    /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
                    (fvm_function_collector_callback(p->second.callback) ||
                     fvm_broadcaster_callback_id(p->second.callback) != 0),
                /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
                FVM_UNSUPPORTED);
            /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
            dst.methods[p->first] = capture_callback(
                /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
                c,
                p->second.callback,
                p->second.userdata,
                /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
                p->second.root,
                seen,
                budget);
            /* [GC:] Граница блока, управляющего жизненным циклом объектов или корней. */
        }
        for (fvm_detail::map<fvm_detail::string, FVM_NativeEntry>::iterator p = src->metamethods.begin();
             p != src->metamethods.end();
             ++p)
        /* [GC:] Граница блока, управляющего жизненным циклом объектов или корней. */
        { /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
            require(
                /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
                !p->second.collector_entry ||
                    /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
                    (fvm_function_collector_callback(p->second.callback) ||
                     fvm_broadcaster_callback_id(p->second.callback) != 0),
                /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
                FVM_UNSUPPORTED);
            /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
            dst.metamethods[p->first] = capture_callback(
                /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
                c,
                p->second.callback,
                p->second.userdata,
                /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
                p->second.root,
                seen,
                budget);
            /* [GC:] Граница блока, управляющего жизненным циклом объектов или корней. */
        }
        for (fvm_detail::map<fvm_detail::string, FVM_AccessorEntry>::iterator p = src->accessors.begin();
             p != src->accessors.end();
             ++p)
        /* [GC:] Граница блока, управляющего жизненным циклом объектов или корней. */
        { /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
            if (project_property(c, src, dst, p->first, p->second, reader, seen, budget))
            {
                continue;
            }
            Accessor a;
            /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
            a.getter =
                /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
                capture_callback(
                    /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
                    c,
                    p->second.getter,
                    p->second.getter ? p->second.userdata : 0,
                    /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
                    p->second.getter ? p->second.root : 0,
                    seen,
                    budget);
            /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
            a.setter =
                /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
                capture_callback(
                    /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
                    c,
                    p->second.setter,
                    p->second.setter ? p->second.userdata : 0,
                    /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
                    p->second.setter ? p->second.root : 0,
                    seen,
                    budget);
            /* [GC:] Операция в блоке управления достижимостью и временем жизни объектов. */
            dst.accessors[p->first] = a;
            /* [GC:] Граница блока, управляющего жизненным циклом объектов или корней. */
        }
        graph.objects.push_back(dst);
    }
    if (!probe)
    {
        /* [GC:] A lease can turn its owner's plain slot into a live accessor.
         * Copy every ordinary object before exporting references to its slots.
         * RU: Аренда может заменить обычный слот живым аксессором.
         * Скопировать обычные объекты до экспорта ссылок на их слоты. */
        for (size_t i = 0; i < seen.size(); ++i)
        {
            Object &record = graph.objects[i];
            if (record.kind == FVM_GRAPH_WORKER_REF)
            {
                unsigned long token = 0;
                const FVM_Result result = fvm_transfer_capture_worker_ref(c, seen[i], &token);
                require(result == FVM_OK, result);
                record.state.number = static_cast<double>(token);
            }
        }
    }
    return graph;
}
