from tyos.__init__ import *
import jsoncfg as json


class VSCodeSettingsType(Enum):
    USER = 0
    MODULE = 1
    FOLDER = 2
    WORKSPACE = 3
    
class VSCodeSettingsFile:
    def __init__(self, type: VSCodeSettingsType, file_path: PathNode, settings: dict = None):
        self.__type = type
        self.__file_path = file_path
        if settings is None:
            self.__settings = dict()
        else:
            if self.type == VSCodeSettingsType.WORKSPACE:
                if "settings" in settings:
                    self.__settings = settings["settings"]
                else:
                    self.__settings = settings
            else:
                self.__settings = settings

    @property
    def type(self):
        return self.__type

    @property
    def file_path(self):
        return self.__file_path

    @property
    def settings(self):
        return self.__settings
    
    @property
    def name(self):
        if self.type == VSCodeSettingsType.USER:
            return "user"
        elif self.type == VSCodeSettingsType.WORKSPACE:
            return "workspace"
        elif self.type == VSCodeSettingsType.FOLDER:
            return str(self.file_path.absolute)
        elif self.type == VSCodeSettingsType.MODULE:
            return str(self.file_path.parent.parent.name)
        else:
            error("unknown settings file type: " + str(self.type))
            return "unknown"
        
    def get_setting(self, key: str):
        # values are loaded in a flattened dictionary, so no need to support nested keys
        # (e.g. "editor.fontSize" is stored as "editor.fontSize" in the dictionary, not as {"editor": {"fontSize": ...}})
        # if key.find(".") > 0:
        #     parts = key.split(".")
        #     current = self.settings
        #     for part in parts:
        #         if part in current:
        #             current = current[part]
        #         else:
        #             return None
        #     return current
        # else:
        
        if key in self.settings:
            return self.settings[key]
        else:
            return None


class VSCodeSettings:
    @staticmethod
    def load_all() -> "VSCodeSettings":
        return load_all_settings()
    
    def __init__(self, raise_errors: bool = True):
        self.user: VSCodeSettingsFile | None = None
        self.workspace: VSCodeSettingsFile | None = None
        self.folders: dict[str, VSCodeSettingsFile] = {}
        self.modules: dict[str, VSCodeSettingsFile] = {}
        self.all = dict[VSCodeSettingsType, VSCodeSettingsFile | dict[str, VSCodeSettingsFile]]()
        self.ordered = list[VSCodeSettingsFile]()
        self.__raise_errors = raise_errors
        self.__auto_resolve = True
        
    @property
    def auto_resolve(self) -> bool:
        return self.__auto_resolve
    @auto_resolve.setter
    def auto_resolve(self, value: bool):
        self.__auto_resolve = value

    def __on_error(self, msg: str):
        if self.__raise_errors:
            raise Exception(msg)
        else:
            warn(msg)
    
    def __reorder_settings(self):
        self.ordered = list[VSCodeSettingsFile]()
        
        if self.user is not None:
            self.ordered.append(self.user)
        
        if self.workspace is not None:
            self.ordered.append(self.workspace)
        
        for _, folder in self.folders.items():
            self.ordered.append(folder)

        for _, module in self.modules.items():
            self.ordered.append(module)
    
    def load_all_settings(self, mods: list[str] = None):
        return load_all_settings(self, mods)

    def add_settings_file(self, settings_file: VSCodeSettingsFile, overwrite: bool = True, reorder: bool = True):
        if settings_file is None:
            self.__on_error("settings file is None")
            return False
        
        if settings_file.type == VSCodeSettingsType.USER:
            if self.user is not None:
                if overwrite:
                    info("overwriting existing user settings file")
                else:
                    self.__on_error("user settings file already exists and overwrite is false")
                    return False
            self.user = settings_file
        elif settings_file.type == VSCodeSettingsType.WORKSPACE:
            if self.workspace is not None:
                if overwrite:
                    info("overwriting existing workspace settings file")
                else:
                    self.__on_error("workspace settings file already exists and overwrite is false")
                    return False
            self.workspace = settings_file
        elif settings_file.type == VSCodeSettingsType.FOLDER:
            if settings_file.name in self.folders:
                if overwrite:
                    info(f"overwriting existing folder settings file for folder: {str(settings_file.file_path.absolute)}")
                else:
                    self.__on_error("folder settings file already exists and overwrite is false")
                    return False
            self.folders[settings_file.name] = settings_file
        elif settings_file.type == VSCodeSettingsType.MODULE:
            if settings_file.name in self.modules:
                if overwrite:
                    info(f"overwriting existing module settings file for module: {settings_file.name}")
                else:
                    self.__on_error("module settings file already exists and overwrite is false")
                    return False
            self.modules[settings_file.name] = settings_file
        else:
            self.__on_error("unsupported settings file type: " + str(settings_file.type))
            return False

        if reorder:
            self.__reorder_settings()

    def add_settings_files(self, overwrite: bool = True, reorder: bool = True, *settings_files: list[VSCodeSettingsFile]):
        if settings_files is None or len(settings_files) < 1:
            self.__on_error("no settings files provided to add")
            return
        
        for settings_file in settings_files:
            self.add_settings_file(settings_file, overwrite=overwrite, reorder=False)

        if reorder:
            self.__reorder_settings()

    def resolve(self, key: str, value: str):
        # https://github.com/DominicVonk/vscode-variables
        if not isinstance(value, str):
            return value
        
        pattern = r"\$\{(.*?)\}"
        matches = re.findall(pattern, value)
        
        for match in matches:
            match = str(match).strip()
            
            if match.startswith("env:"):
                env_var = match[4:].strip()
                replacement = os.environ.get(env_var, None)
                if replacement is not None:
                    value = value.replace(f"${{{match}}}", replacement)
                else:
                    warn(f"environment variable '{env_var}' is not set, cannot resolve in value '{value}'")
            elif match.startswith("config:"):
                config_key = match[7:].strip()
                replacement = self.get_setting(config_key)
                if replacement is not None:
                    value = value.replace(f"${{{match}}}", str(replacement))
                else:
                    warn(f"could not resolve config key '{config_key}' in value '{value}'")
            elif match.startswith("t3:"):
                # special case for t3 config values, which may cause recursion if not handled specially
                # since t3_config is a combination of base values plus module value overrides 
                # which all must be loaded first, also config values may reference other t3: keys, etc.
                t3_key = match[3:].strip()
                replacement = None # TODO: implement t3 config lookup
                if replacement is not None:
                    value = value.replace(f"${{{match}}}", str(replacement))
                else:
                    warn(f"could not resolve t3_config key '{match}' in value '{value}'")
            elif match == "workspaceFolder":
                # makes the assumption that the workspace is tyos
                replacement = TYOS_DIR.absolute
                value = value.replace(f"${{{match}}}", TYOS_DIR.absolute)
            elif match in ("homeDir", "userHome"):
                replacement = os.path.expanduser("~")
                value = value.replace(f"${{{match}}}", replacement)
            elif match == "cwd":
                replacement = os.getcwd()
                value = value.replace(f"${{{match}}}", replacement)
            else:
                warn(f"unknown variable type '{match}' in setting '{key}' value: '{value}', defaulting to lookup as setting key")
                replacement = self.get_setting(match)
                if replacement is not None:
                    value = value.replace(f"${{{match}}}", str(replacement))
                else:
                    warn(f"could not resolve variable '{match}' in value '{value}'")
        
        return value

    def get_settings(self, type: VSCodeSettingsType) -> VSCodeSettingsFile | dict[str, VSCodeSettingsFile] | None:
        if type == VSCodeSettingsType.USER:
            return self.user
        elif type == VSCodeSettingsType.WORKSPACE:
            return self.workspace
        elif type == VSCodeSettingsType.FOLDER:
            return self.folders
        elif type == VSCodeSettingsType.MODULE:
            return self.modules
        else:
            self.__on_error("unsupported settings file type: " + str(type))
            return None

    def get_setting(self, key: str, type: VSCodeSettingsType = None):
        if type is not None:
            settings_files = self.get_settings(type)
            if settings_files is None:
                return None
            elif isinstance(settings_files, VSCodeSettingsFile):
                settings_files = [settings_files]
            elif isinstance(settings_files, dict):
                settings_files = list(settings_files.values())
            else:
                self.__on_error("unexpected settings file type: " + str(type(settings_files)))
                return None
            
            for settings_file in settings_files:
                if settings_file is None:
                    continue
                
                val = settings_file.get_setting(key)
                if val is not None:
                    if self.auto_resolve and isinstance(val, str):
                        return self.resolve(key, val)
                    elif isinstance(val, list):
                        # resolve any strings in the array
                        return [self.resolve(key, v) if isinstance(v, str) else v for v in val]
                    else:
                        return val
        else:
            # search all settings files in order: user, workspace, folder, module
            for i in self.ordered:
                val = i.get_setting(key)
                if val is not None:
                    if self.auto_resolve and isinstance(val, str):
                        return self.resolve(key, val)
                    elif isinstance(val, list):
                        # resolve any strings in the array
                        return [self.resolve(key, v) if isinstance(v, str) else v for v in val]
                    else:
                        return val
                
        return None
        
    def get_bool(self, key: str, type: VSCodeSettingsType = None) -> bool | None:
        value = self.get_setting(key, type=type)
        if value is None:
            return None
        if isinstance(value, bool):
            return value
        if isinstance(value, str):
            if value.lower() in ("true", "yes", "1"):
                return True
            elif value.lower() in ("false", "no", "0"):
                return False
        if isinstance(value, (int, float)):
            return value != 0
        self.__on_error(f"setting '{key}' is not a boolean: {str(value)}")
        return None
    
    def get_int(self, key: str, type: VSCodeSettingsType = None) -> int | None:
        value = self.get_setting(key, type=type)
        if value is None:
            return None
        if isinstance(value, int):
            return value
        if isinstance(value, float):
            return int(value)
        if isinstance(value, str):
            try:
                return int(value)
            except ValueError:
                self.__on_error(f"setting '{key}' string value is not an integer: {value}")
                return None
        self.__on_error(f"setting '{key}' is not an integer: {str(value)}")
        return None
    
    def get_number(self, key: str, type: VSCodeSettingsType = None) -> float | None:
        value = self.get_setting(key, type=type)
        if value is None:
            return None
        if isinstance(value, (int, float)):
            return float(value)
        if isinstance(value, str):
            try:
                return float(value)
            except ValueError:
                self.__on_error(f"setting '{key}' string value is not a number: {value}")
                return None
        self.__on_error(f"setting '{key}' is not a number: {str(value)}")
        return None
    
    def get_str(self, key: str, type: VSCodeSettingsType = None) -> str | None:
        value = self.get_setting(key, type=type)
        if value is None:
            return None
        if isinstance(value, str):
            return value
        else:
            warn(f"setting '{key}' is not a string, converting to string")
            return str(value)
        
    def get_array(self, key: str, type: VSCodeSettingsType = None) -> list | None:
        value = self.get_setting(key, type=type)
        if value is None:
            return None
        if isinstance(value, list):
            return value
        self.__on_error(f"setting '{key}' is not an array: " + str(value))
        return None
    
    def get_obj(self, key: str, type: VSCodeSettingsType = None) -> dict | None:
        value = self.get_setting(key, type=type)
        if value is None:
            return None
        if isinstance(value, dict):
            return value
        self.__on_error(f"setting '{key}' is not an object: " + str(value))
        return None
    
    def reload(self):
        load_all_settings()


def load_vscode_settings(settings_file: PathType) -> dict | None:
    settings_path = path(settings_file)
    
    if not settings_path or not settings_path.exists:
        error("vscode settings file does not exist: " + str(settings_path.absolute if settings_path else "None"))
        return None
    
    json_str = settings_path.read_all()
    result = json.loads(json_str)
    return result

def load_vscode_user_settings():
    user_settings_path = path("~/.config/Code/User/settings.json")
    settings = load_vscode_settings(user_settings_path)
    
    if settings is None:
        warn("user settings.json not found at path: " + str(user_settings_path.absolute))
        return None

    return VSCodeSettingsFile(VSCodeSettingsType.USER, user_settings_path, settings)

def load_folder_settings(folder: PathType):
    folder_path = path(folder)
    
    if not folder_path or not folder_path.exists or not folder_path.is_dir:
        warn("folder does not exist: " + str(folder_path.absolute if folder_path else "None"))
        return None
    
    settings_path = folder_path[".vscode/settings.json"]
    
    if not settings_path.exists:
        warn("settings.json file does not exist for folder: " + str(settings_path.absolute))
        return None
    
    settings = load_vscode_settings(settings_path)
    
    if settings is None:
        raise Exception("failed to load vscode folder settings from: " + str(settings_path.absolute))

    return VSCodeSettingsFile(VSCodeSettingsType.FOLDER, folder_path, settings)

def load_tyos_workspace_settings(load_folders: bool = False):
    file = TYOS_DIR["tyos.code-workspace"]
    settings_file = load_vscode_settings(file)
    
    if settings_file is None:
        raise Exception("failed to load tyos.code-workspace file from: " + str(file.absolute))
    
    ws_settings = None
    
    if "settings" not in settings_file:
        warn("tyos workspace file, missing 'settings' element")
    else:
        ws_settings = VSCodeSettingsFile(VSCodeSettingsType.WORKSPACE, file, settings_file["settings"])
    
    if load_folders:
        folder_settings = []
        
        if "folders" in settings_file:
            for folder in settings_file["folders"]:
                if "path" in folder:
                    folder_path = path(folder["path"], root_dir=TYOS_DIR)
                    if folder_path and folder_path.exists and folder_path.is_dir:
                        fsettings = load_folder_settings(folder_path)

                        if fsettings is None:
                            warn(f"failed to load vscode settings for workspace folder: {str(folder_path.absolute)}")
                            continue

                        folder_settings.append(fsettings)
                    else:
                        warn(f"workspace folder path does not exist or is not a directory: {str(folder_path.absolute if folder_path else 'None')}")
                else:
                    warn("workspace folder entry missing 'path' element")
        else:
            warn("workspace file does not contain any folders")

        return (ws_settings, folder_settings)
    else:
        return ws_settings

def load_settings_type(type: VSCodeSettingsType, folder: PathType = None, mods: list[str] = None):
    if type == VSCodeSettingsType.USER:
        return load_vscode_user_settings()
    elif type == VSCodeSettingsType.WORKSPACE:
        return load_tyos_workspace_settings()
    elif type == VSCodeSettingsType.FOLDER:
        if folder is None:
            raise Exception("folder path must be provided to load folder settings")
        return load_folder_settings(folder)
    elif type == VSCodeSettingsType.MODULE:
        if mods is None or len(mods) < 1:
            raise Exception("at least one module name must be provided to load module settings")
        all_settings = dict()
        for mod in mods:
            mod_settings_path = TYOS_DIR["mods"][mod][".vscode/settings.json"]
            if not mod_settings_path.exists:
                raise Exception(f"module '{mod}' does not have a vscode settings file: " + str(mod_settings_path.absolute))
            mod_settings = load_vscode_settings(mod_settings_path)
            all_settings.update(mod_settings)
        return all_settings
    else:
        raise Exception("unsupported settings type: " + str(type))

def load_all_settings(all_settings: VSCodeSettings = None, mods: list[str] = None) -> VSCodeSettings:
    if all_settings is None:
        all_settings = VSCodeSettings(raise_errors=False)
        
    all_settings.add_settings_file(load_vscode_user_settings())
    
    ws_settings, folder_settings = load_tyos_workspace_settings(load_folders=True)
    all_settings.add_settings_file(ws_settings)
    all_settings.add_settings_files(*folder_settings)
    
    if mods is None:
        mods = all_settings.get_array("t3.modulesIncluded")
        if mods is not None and isinstance(mods, list):
            mods = [str(m) for m in mods if isinstance(m, str)]
    
    if mods is not None and len(mods) > 0:
        for mod in mods:
            mod_settings_path = TYOS_DIR["mods"][mod][".vscode/settings.json"]
            if mod_settings_path.exists:
                mod_settings = load_vscode_settings(mod_settings_path)
                all_settings.add_settings_file(VSCodeSettingsFile(VSCodeSettingsType.MODULE, mod_settings_path, mod_settings))
    
    return all_settings


if __name__ == "__main__":
    settings = load_all_settings()
    
    for s in settings.ordered:
        print(f"Settings from {s.type.name} '{s.name}':")
        for key, value in s.settings.items():
            print(f"  {key}: {value}")
        print()