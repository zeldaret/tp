local Settings = {}

local function fieldDefault(field)
	if field.default ~= nil then
		return field.default
	end
	if field.kind == "bool" then
		return false
	end
	if field.kind == "enum" and field.options and field.options[1] then
		return field.options[1].value
	end
	return nil
end

local function collectFields(group)
	local fields = {}
	if type(group.sections) == "table" then
		for _, section in ipairs(group.sections) do
			for _, field in ipairs(section.fields or {}) do
				table.insert(fields, field)
			end
		end
	end
	for _, field in ipairs(group.fields or {}) do
		table.insert(fields, field)
	end
	return fields
end

function Settings.defaults(schema)
	local out = {}
	if type(schema) ~= "table" then
		return out
	end
	for _, group in ipairs(schema.groups or {}) do
		for _, field in ipairs(collectFields(group)) do
			if field.key then
				out[field.key] = fieldDefault(field)
			end
		end
	end
	return out
end

function Settings.apply(schema, target)
	if type(target) ~= "table" then
		target = {}
	end
	local base = Settings.defaults(schema)
	for key, value in pairs(base) do
		if target[key] == nil then
			target[key] = value
		end
	end
	return target
end

function Settings.validate(schema, values)
	local errors = {}
	if type(schema) ~= "table" or type(values) ~= "table" then
		return false, { "invalid schema or values" }
	end
	for _, group in ipairs(schema.groups or {}) do
		for _, field in ipairs(collectFields(group)) do
			local key = field.key
			if key then
				local value = values[key]
				if field.kind == "bool" and value ~= nil and type(value) ~= "boolean" then
					table.insert(errors, key .. " must be boolean")
				elseif field.kind == "enum" and value ~= nil then
					local ok = false
					for _, opt in ipairs(field.options or {}) do
						if opt.value == value then
							ok = true
							break
						end
					end
					if not ok then
						table.insert(errors, key .. " has invalid enum value")
					end
				end
			end
		end
	end
	return #errors == 0, errors
end

function Settings.toUiState(schema, values)
	local out = {
		groups = {},
		values = if type(values) == "table" then values else {},
	}
	if type(schema) ~= "table" then
		return out
	end
	for _, group in ipairs(schema.groups or {}) do
		table.insert(out.groups, {
			id = group.id,
			title = group.title,
			kind = group.kind,
			key = group.key,
			fields = group.fields,
			sections = group.sections,
		})
	end
	return out
end

return Settings
