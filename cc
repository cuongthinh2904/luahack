-- =============================================================
-- ULTRA TOOL v4.2 - THỊNH CẦN THƠ EDITION
-- Kết hợp: Auto Run (ĐÃ SỬA) + Noclip + Tường Siêu Chặn
-- =============================================================

local Players = game:GetService("Players")
local Workspace = game:GetService("Workspace")
local CoreGui = game:GetService("CoreGui")
local RunService = game:GetService("RunService")
local VirtualUser = game:GetService("VirtualUser")
local LocalPlayer = Players.LocalPlayer

-- 1. DỌN DẸP UI CŨ
if CoreGui:FindFirstChild("UltraTool_v4") then
    CoreGui.UltraTool_v4:Destroy()
end

-- 2. BIẾN TOÀN CỤC
local SavedPositions = {}
local IsRunning = false
local NoclipEnabled = false
local WallEnabled = false
local AutoRunSpeed = 80
local FlySpeed = 60
local BodyVel = nil
local BarrierPart = nil
local SteppedConnection = nil
local RenderSteppedConnection = nil
local WallCheckConnection = nil

-- === CẤU HÌNH TƯỜNG ===
local PointA = Vector3.new(135.985291, 3.17998266, 138.032028)
local PointB = Vector3.new(1275.04187, 3.17999005, 137.223465)
local WallOffset = 4
local WallHeight = 300
local WallThickness = 6
local WallExtend = 200

-- 3. ANTI-AFK
LocalPlayer.Idled:Connect(function()
    VirtualUser:CaptureController()
    VirtualUser:ClickButton2(Vector2.new())
end)

-- 4. HÀM CHẶN MUA GAMEPASS
local function HookPurchase()
    local success, err = pcall(function()
        local mt = getrawmetatable(game)
        local oldNamecall = mt.__namecall
        setreadonly(mt, false)

        mt.__namecall = newcclosure(function(self, ...)
            local method = getnamecallmethod()
            if NoclipEnabled and (method == "PromptGamePassPurchase" or method == "PromptProductPurchase" or method == "PromptPurchase") then
                return nil
            end
            return oldNamecall(self, ...)
        end)
        setreadonly(mt, true)
    end)
    
    if not success then
        warn("⚠️ Executor không hỗ trợ Hook Metatable")
    end
end
HookPurchase()

-- 5. HÀM TẠO TƯỜNG SIÊU CHẶN
local function CreateWall()
    if Workspace:FindFirstChild("GridBorder") then 
        Workspace.GridBorder:Destroy() 
    end

    local Wall = Instance.new("Part")
    Wall.Name = "GridBorder"
    Wall.Anchored = true
    Wall.CanCollide = true
    Wall.Transparency = 0.4
    Wall.Color = Color3.fromRGB(255, 0, 100)
    Wall.Material = Enum.Material.ForceField
    Wall.Parent = Workspace

    -- Tính toán với phần kéo dài
    local AB_Vector = (PointB - PointA).Unit
    local ExtendedPointA = PointA - (AB_Vector * WallExtend)
    local ExtendedPointB = PointB + (AB_Vector * WallExtend)
    
    local Distance = (ExtendedPointA - ExtendedPointB).Magnitude
    local MidPoint = (ExtendedPointA + ExtendedPointB) / 2
    
    local RightDir = Vector3.new(-AB_Vector.Z, 0, AB_Vector.X).Unit
    local FinalPos = MidPoint + (RightDir * WallOffset)
    
    Wall.Size = Vector3.new(WallThickness, WallHeight, Distance)
    Wall.CFrame = CFrame.lookAt(FinalPos, FinalPos + AB_Vector)
    Wall.Position = Vector3.new(FinalPos.X, WallHeight / 2, FinalPos.Z)
    
    -- Texture
    for _, face in pairs({"Front", "Back", "Left", "Right"}) do
        local Tex = Instance.new("Texture")
        Tex.Texture = "rbxassetid://6071575925"
        Tex.Face = face
        Tex.StudsPerTileU = 5
        Tex.StudsPerTileV = 5
        Tex.Transparency = 0.2
        Tex.Parent = Wall
    end
    
    -- Ánh sáng
    local Light = Instance.new("PointLight")
    Light.Brightness = 8
    Light.Range = 40
    Light.Color = Color3.fromRGB(255, 0, 100)
    Light.Parent = Wall
    
    BarrierPart = Wall
    return Wall
end

-- 6. HÀM CHỐNG NOCLIP QUA TƯỜNG
local function EnforceWallCollision()
    if not WallEnabled or not BarrierPart or not BarrierPart.Parent then return end
    if not LocalPlayer.Character then return end
    
    local root = LocalPlayer.Character:FindFirstChild("HumanoidRootPart")
    if not root then return end
    
    local relCF = BarrierPart.CFrame:ToObjectSpace(root.CFrame)
    local relPos = relCF.Position
    local safeZone = WallThickness / 2 + 1
    
    if math.abs(relPos.X) < safeZone then
        local pushSide = (relPos.X > 0) and 1 or -1
        local targetX = (safeZone + 2) * pushSide
        
        local newRelPos = Vector3.new(targetX, relPos.Y, relPos.Z)
        local worldPos = BarrierPart.CFrame:ToWorldSpace(CFrame.new(newRelPos))
        
        root.CFrame = CFrame.new(worldPos.Position) * (root.CFrame - root.CFrame.Position)
        
        if root:FindFirstChild("UltraFlyVelocity") then
            root.UltraFlyVelocity.Velocity = Vector3.zero
        end
        root.AssemblyLinearVelocity = Vector3.zero
    end
end

-- 7. HÀM NOCLIP + FLY
local function HandleNoclip()
    if not NoclipEnabled or not LocalPlayer.Character then return end
    
    local char = LocalPlayer.Character
    local root = char:FindFirstChild("HumanoidRootPart")
    local hum = char:FindFirstChild("Humanoid")
    
    for _, part in pairs(char:GetDescendants()) do
        if part:IsA("BasePart") and part.CanCollide then
            part.CanCollide = false
        end
    end
    
    if root and hum and BodyVel and BodyVel.Parent == root then
        local moveDir = hum.MoveDirection
        if moveDir.Magnitude > 0 then
            BodyVel.Velocity = moveDir * FlySpeed
        else
            BodyVel.Velocity = Vector3.zero
        end
    elseif NoclipEnabled and root and not root:FindFirstChild("UltraFlyVelocity") then
        BodyVel = Instance.new("BodyVelocity")
        BodyVel.Name = "UltraFlyVelocity"
        BodyVel.Parent = root
        BodyVel.MaxForce = Vector3.new(1e9, 1e9, 1e9)
        BodyVel.Velocity = Vector3.zero
    end
end

-- 8. HÀM AUTO RUN (ĐÃ SỬA LỖI)
local function AutoRunRoute(mode)
    if IsRunning then 
        StatusLbl.Text = "⚠️ Đang chạy, hãy đợi!"
        return 
    end
    
    if #SavedPositions == 0 then 
        StatusLbl.Text = "⚠️ Chưa có điểm nào!"
        return 
    end
    
    IsRunning = true
    local startIdx, endIdx, step = 1, #SavedPositions, 1
    if mode == "DOWN" then 
        startIdx, endIdx, step = #SavedPositions, 1, -1 
    end

    task.spawn(function()
        for i = startIdx, endIdx, step do
            if not IsRunning then 
                StatusLbl.Text = "⏹️ Đã dừng bởi người dùng"
                break 
            end
            
            local char = LocalPlayer.Character
            if not char then 
                StatusLbl.Text = "❌ Nhân vật bị mất!"
                break 
            end
            
            local root = char:FindFirstChild("HumanoidRootPart")
            local hum = char:FindFirstChild("Humanoid")
            
            if not root or not hum then 
                StatusLbl.Text = "❌ Lỗi HumanoidRootPart!"
                break 
            end
            
            if hum.Health <= 0 then
                StatusLbl.Text = "❌ Nhân vật đã chết!"
                break
            end
            
            local targetPos = SavedPositions[i]
            StatusLbl.Text = string.format("🏃‍♂️ Đang chạy: %d/%d", i, #SavedPositions)
            
            local maxAttempts = 500
            local attempts = 0
            
            while (root.Position - targetPos.Position).Magnitude > 3 and attempts < maxAttempts do
                attempts = attempts + 1
                
                if not IsRunning then 
                    StatusLbl.Text = "⏹️ Đã dừng"
                    break 
                end
                
                char = LocalPlayer.Character
                if not char then break end
                
                root = char:FindFirstChild("HumanoidRootPart")
                hum = char:FindFirstChild("Humanoid")
                
                if not root or not hum or hum.Health <= 0 then 
                    break 
                end
                
                local direction = (targetPos.Position - root.Position).Unit
                local distance = (root.Position - targetPos.Position).Magnitude
                
                if NoclipEnabled and BodyVel and BodyVel.Parent == root then
                    local currentSpeed = math.min(AutoRunSpeed, distance * 10)
                    BodyVel.Velocity = direction * currentSpeed
                else
                    local step = math.min(AutoRunSpeed * 0.03, distance)
                    root.CFrame = root.CFrame + (direction * step)
                end
                
                task.wait(0.03)
            end
            
            if attempts >= maxAttempts then
                StatusLbl.Text = "⚠️ Không thể đến điểm " .. i
                break
            end
            
            if BodyVel and BodyVel.Parent then 
                BodyVel.Velocity = Vector3.zero 
            end
            
            StatusLbl.Text = string.format("✅ Đã đến điểm %d/%d", i, #SavedPositions)
            task.wait(0.15)
        end
        
        IsRunning = false
        
        if char and root then
            StatusLbl.Text = "🎉 Hoàn thành lộ trình!"
            if BodyVel and BodyVel.Parent then 
                BodyVel.Velocity = Vector3.zero 
            end
        end
    end)
end

-- 9. TẠO GIAO DIỆN
local ScreenGui = Instance.new("ScreenGui")
ScreenGui.Name = "UltraTool_v4"
ScreenGui.Parent = CoreGui
ScreenGui.ResetOnSpawn = false

local MainFrame = Instance.new("Frame")
MainFrame.Parent = ScreenGui
MainFrame.BackgroundColor3 = Color3.fromRGB(20, 20, 30)
MainFrame.Position = UDim2.new(0.5, -160, 0.5, -280)
MainFrame.Size = UDim2.new(0, 320, 0, 560)
MainFrame.Active = true
MainFrame.Draggable = true
Instance.new("UICorner", MainFrame).CornerRadius = UDim.new(0, 12)
local Stroke = Instance.new("UIStroke", MainFrame)
Stroke.Color = Color3.fromRGB(255, 0, 100)
Stroke.Thickness = 3

local Title = Instance.new("TextLabel")
Title.Parent = MainFrame
Title.Text = "🔥 ULTRA TOOL v4.2\nThịnh Cần Thơ Edition"
Title.Font = Enum.Font.GothamBlack
Title.TextColor3 = Color3.fromRGB(255, 255, 0)
Title.TextSize = 18
Title.Size = UDim2.new(1, -40, 0, 60)
Title.Position = UDim2.new(0, 10, 0, 5)
Title.BackgroundTransparency = 1
Title.TextXAlignment = Enum.TextXAlignment.Left
Title.TextWrapped = true

local CloseBtn = Instance.new("TextButton")
CloseBtn.Parent = MainFrame
CloseBtn.Text = "×"
CloseBtn.Font = Enum.Font.GothamBold
CloseBtn.TextColor3 = Color3.fromRGB(255, 80, 80)
CloseBtn.TextSize = 30
CloseBtn.BackgroundTransparency = 1
CloseBtn.Size = UDim2.new(0, 40, 0, 40)
CloseBtn.Position = UDim2.new(1, -40, 0, 0)
CloseBtn.MouseButton1Click:Connect(function()
    IsRunning = false
    task.wait(0.1)
    
    if BodyVel then BodyVel:Destroy() end
    if BarrierPart then BarrierPart:Destroy() end
    if SteppedConnection then SteppedConnection:Disconnect() end
    if RenderSteppedConnection then RenderSteppedConnection:Disconnect() end
    if WallCheckConnection then WallCheckConnection:Disconnect() end
    ScreenGui:Destroy()
end)

local yOffset = 70

local BtnNoclip = Instance.new("TextButton")
BtnNoclip.Parent = MainFrame
BtnNoclip.Text = "👻 NOCLIP: OFF"
BtnNoclip.Font = Enum.Font.GothamBold
BtnNoclip.BackgroundColor3 = Color3.fromRGB(60, 60, 70)
BtnNoclip.TextColor3 = Color3.fromRGB(200, 200, 200)
BtnNoclip.Size = UDim2.new(1, -20, 0, 40)
BtnNoclip.Position = UDim2.new(0, 10, 0, yOffset)
Instance.new("UICorner", BtnNoclip).CornerRadius = UDim.new(0, 8)
yOffset = yOffset + 50

local BtnWall = Instance.new("TextButton")
BtnWall.Parent = MainFrame
BtnWall.Text = "🧱 TƯỜNG SIÊU CHẶN: OFF"
BtnWall.Font = Enum.Font.GothamBold
BtnWall.BackgroundColor3 = Color3.fromRGB(60, 60, 70)
BtnWall.TextColor3 = Color3.fromRGB(200, 200, 200)
BtnWall.Size = UDim2.new(1, -20, 0, 40)
BtnWall.Position = UDim2.new(0, 10, 0, yOffset)
Instance.new("UICorner", BtnWall).CornerRadius = UDim.new(0, 8)
yOffset = yOffset + 50

local BtnSave = Instance.new("TextButton")
BtnSave.Parent = MainFrame
BtnSave.Text = "📍 LƯU VỊ TRÍ"
BtnSave.Font = Enum.Font.GothamBold
BtnSave.BackgroundColor3 = Color3.fromRGB(0, 200, 100)
BtnSave.TextColor3 = Color3.fromRGB(255, 255, 255)
BtnSave.Size = UDim2.new(1, -20, 0, 40)
BtnSave.Position = UDim2.new(0, 10, 0, yOffset)
Instance.new("UICorner", BtnSave).CornerRadius = UDim.new(0, 8)
yOffset = yOffset + 50

local BtnAutoRun = Instance.new("TextButton")
BtnAutoRun.Parent = MainFrame
BtnAutoRun.Text = "▶️ CHẠY TỰ ĐỘNG (UP)"
BtnAutoRun.Font = Enum.Font.GothamBold
BtnAutoRun.BackgroundColor3 = Color3.fromRGB(0, 150, 255)
BtnAutoRun.TextColor3 = Color3.fromRGB(255, 255, 255)
BtnAutoRun.Size = UDim2.new(0.48, 0, 0, 40)
BtnAutoRun.Position = UDim2.new(0, 10, 0, yOffset)
Instance.new("UICorner", BtnAutoRun).CornerRadius = UDim.new(0, 8)

local BtnAutoRunDown = Instance.new("TextButton")
BtnAutoRunDown.Parent = MainFrame
BtnAutoRunDown.Text = "◀️ CHẠY NGƯỢC (DOWN)"
BtnAutoRunDown.Font = Enum.Font.GothamBold
BtnAutoRunDown.BackgroundColor3 = Color3.fromRGB(255, 150, 0)
BtnAutoRunDown.TextColor3 = Color3.fromRGB(255, 255, 255)
BtnAutoRunDown.Size = UDim2.new(0.48, 0, 0, 40)
BtnAutoRunDown.Position = UDim2.new(0.52, 0, 0, yOffset)
Instance.new("UICorner", BtnAutoRunDown).CornerRadius = UDim.new(0, 8)
yOffset = yOffset + 50

local BtnStop = Instance.new("TextButton")
BtnStop.Parent = MainFrame
BtnStop.Text = "⏹️ DỪNG"
BtnStop.Font = Enum.Font.GothamBold
BtnStop.BackgroundColor3 = Color3.fromRGB(200, 60, 60)
BtnStop.TextColor3 = Color3.fromRGB(255, 255, 255)
BtnStop.Size = UDim2.new(1, -20, 0, 40)
BtnStop.Position = UDim2.new(0, 10, 0, yOffset)
Instance.new("UICorner", BtnStop).CornerRadius = UDim.new(0, 8)
yOffset = yOffset + 50

local StatusLbl = Instance.new("TextLabel")
StatusLbl.Parent = MainFrame
StatusLbl.Text = "✅ Sẵn sàng"
StatusLbl.Font = Enum.Font.SourceSansItalic
StatusLbl.TextColor3 = Color3.fromRGB(150, 255, 150)
StatusLbl.Size = UDim2.new(1, 0, 0, 25)
StatusLbl.Position = UDim2.new(0, 0, 0, yOffset)
StatusLbl.BackgroundTransparency = 1
StatusLbl.TextSize = 14
yOffset = yOffset + 30

local ScrollList = Instance.new("ScrollingFrame")
ScrollList.Parent = MainFrame
ScrollList.BackgroundColor3 = Color3.fromRGB(35, 35, 45)
ScrollList.Position = UDim2.new(0, 10, 0, yOffset)
ScrollList.Size = UDim2.new(1, -20, 1, -(yOffset + 10))
ScrollList.ScrollBarThickness = 6
Instance.new("UICorner", ScrollList).CornerRadius = UDim.new(0, 8)
local UIListLayout = Instance.new("UIListLayout")
UIListLayout.Parent = ScrollList
UIListLayout.Padding = UDim.new(0, 5)

local function UpdateList()
    for _, child in pairs(ScrollList:GetChildren()) do 
        if child:IsA("Frame") then 
            child:Destroy() 
        end 
    end
    
    for i, pos in ipairs(SavedPositions) do
        local Row = Instance.new("Frame")
        Row.Parent = ScrollList
        Row.Size = UDim2.new(1, -6, 0, 40)
        Row.BackgroundColor3 = Color3.fromRGB(50, 50, 60)
        Instance.new("UICorner", Row).CornerRadius = UDim.new(0, 6)
        
        local TPBtn = Instance.new("TextButton")
        TPBtn.Parent = Row
        TPBtn.Text = string.format("  %d. Điểm %d", i, i)
        TPBtn.Size = UDim2.new(1, -45, 1, 0)
        TPBtn.BackgroundTransparency = 1
        TPBtn.TextColor3 = Color3.fromRGB(255, 255, 255)
        TPBtn.Font = Enum.Font.GothamBold
        TPBtn.TextXAlignment = Enum.TextXAlignment.Left
        TPBtn.TextSize = 14
        TPBtn.MouseButton1Click:Connect(function()
            if IsRunning then 
                StatusLbl.Text = "⚠️ Đang chạy, không thể TP!"
                return 
            end
            if LocalPlayer.Character and LocalPlayer.Character:FindFirstChild("HumanoidRootPart") then
                LocalPlayer.Character.HumanoidRootPart.CFrame = pos
                StatusLbl.Text = "⚡ TP đến điểm " .. i
            end
        end)
        
        local DelBtn = Instance.new("TextButton")
        DelBtn.Parent = Row
        DelBtn.Text = "🗑️"
        DelBtn.Size = UDim2.new(0, 40, 1, 0)
        DelBtn.Position = UDim2.new(1, -40, 0, 0)
        DelBtn.BackgroundColor3 = Color3.fromRGB(200, 60, 60)
        DelBtn.TextColor3 = Color3.fromRGB(255, 255, 255)
        DelBtn.Font = Enum.Font.GothamBold
        DelBtn.TextSize = 16
        Instance.new("UICorner", DelBtn).CornerRadius = UDim.new(0, 6)
        DelBtn.MouseButton1Click:Connect(function()
            if IsRunning then 
                StatusLbl.Text = "⚠️ Đang chạy, không thể xóa!"
                return 
            end
            table.remove(SavedPositions, i)
            UpdateList()
            StatusLbl.Text = "🗑️ Đã xóa điểm " .. i
Enjoying Rentry? Please donate and help keep us alive! Donate on KoFi
-- =============================================================
-- ULTRA TOOL v4.2 - THỊNH CẦN THƠ EDITION
-- Kết hợp: Auto Run (ĐÃ SỬA) + Noclip + Tường Siêu Chặn
-- =============================================================

local Players = game:GetService("Players")
local Workspace = game:GetService("Workspace")
local CoreGui = game:GetService("CoreGui")
local RunService = game:GetService("RunService")
local VirtualUser = game:GetService("VirtualUser")
local LocalPlayer = Players.LocalPlayer

-- 1. DỌN DẸP UI CŨ
if CoreGui:FindFirstChild("UltraTool_v4") then
CoreGui.UltraTool_v4:Destroy()
end

-- 2. BIẾN TOÀN CỤC
local SavedPositions = {}
local IsRunning = false
local NoclipEnabled = false
local WallEnabled = false
local AutoRunSpeed = 80
local FlySpeed = 60
local BodyVel = nil
local BarrierPart = nil
local SteppedConnection = nil
local RenderSteppedConnection = nil
local WallCheckConnection = nil

-- === CẤU HÌNH TƯỜNG ===
local PointA = Vector3.new(135.985291, 3.17998266, 138.032028)
local PointB = Vector3.new(1275.04187, 3.17999005, 137.223465)
local WallOffset = 4
local WallHeight = 300
local WallThickness = 6
local WallExtend = 200

-- 3. ANTI-AFK
LocalPlayer.Idled:Connect(function()
VirtualUser:CaptureController()
VirtualUser:ClickButton2(Vector2.new())
end)

-- 4. HÀM CHẶN MUA GAMEPASS
local function HookPurchase()
local success, err = pcall(function()
local mt = getrawmetatable(game)
local oldNamecall = mt.__namecall
setreadonly(mt, false)

    mt.__namecall = newcclosure(function(self, ...)
        local method = getnamecallmethod()
        if NoclipEnabled and (method == "PromptGamePassPurchase" or method == "PromptProductPurchase" or method == "PromptPurchase") then
            return nil
        end
        return oldNamecall(self, ...)
    end)
    setreadonly(mt, true)
end)

if not success then
    warn("⚠️ Executor không hỗ trợ Hook Metatable")
end
end
HookPurchase()

-- 5. HÀM TẠO TƯỜNG SIÊU CHẶN
local function CreateWall()
if Workspace:FindFirstChild("GridBorder") then
Workspace.GridBorder:Destroy()
end

local Wall = Instance.new("Part")
Wall.Name = "GridBorder"
Wall.Anchored = true
Wall.CanCollide = true
Wall.Transparency = 0.4
Wall.Color = Color3.fromRGB(255, 0, 100)
Wall.Material = Enum.Material.ForceField
Wall.Parent = Workspace

-- Tính toán với phần kéo dài
local AB_Vector = (PointB - PointA).Unit
local ExtendedPointA = PointA - (AB_Vector * WallExtend)
local ExtendedPointB = PointB + (AB_Vector * WallExtend)

local Distance = (ExtendedPointA - ExtendedPointB).Magnitude
local MidPoint = (ExtendedPointA + ExtendedPointB) / 2

local RightDir = Vector3.new(-AB_Vector.Z, 0, AB_Vector.X).Unit
local FinalPos = MidPoint + (RightDir * WallOffset)

Wall.Size = Vector3.new(WallThickness, WallHeight, Distance)
Wall.CFrame = CFrame.lookAt(FinalPos, FinalPos + AB_Vector)
Wall.Position = Vector3.new(FinalPos.X, WallHeight / 2, FinalPos.Z)

-- Texture
for _, face in pairs({"Front", "Back", "Left", "Right"}) do
    local Tex = Instance.new("Texture")
    Tex.Texture = "rbxassetid://6071575925"
    Tex.Face = face
    Tex.StudsPerTileU = 5
    Tex.StudsPerTileV = 5
    Tex.Transparency = 0.2
    Tex.Parent = Wall
end

-- Ánh sáng
local Light = Instance.new("PointLight")
Light.Brightness = 8
Light.Range = 40
Light.Color = Color3.fromRGB(255, 0, 100)
Light.Parent = Wall

BarrierPart = Wall
return Wall
end

-- 6. HÀM CHỐNG NOCLIP QUA TƯỜNG
local function EnforceWallCollision()
if not WallEnabled or not BarrierPart or not BarrierPart.Parent then return end
if not LocalPlayer.Character then return end

local root = LocalPlayer.Character:FindFirstChild("HumanoidRootPart")
if not root then return end

local relCF = BarrierPart.CFrame:ToObjectSpace(root.CFrame)
local relPos = relCF.Position
local safeZone = WallThickness / 2 + 1

if math.abs(relPos.X) < safeZone then
    local pushSide = (relPos.X > 0) and 1 or -1
    local targetX = (safeZone + 2) * pushSide

    local newRelPos = Vector3.new(targetX, relPos.Y, relPos.Z)
    local worldPos = BarrierPart.CFrame:ToWorldSpace(CFrame.new(newRelPos))

    root.CFrame = CFrame.new(worldPos.Position) * (root.CFrame - root.CFrame.Position)

    if root:FindFirstChild("UltraFlyVelocity") then
        root.UltraFlyVelocity.Velocity = Vector3.zero
    end
    root.AssemblyLinearVelocity = Vector3.zero
end
end

-- 7. HÀM NOCLIP + FLY
local function HandleNoclip()
if not NoclipEnabled or not LocalPlayer.Character then return end

local char = LocalPlayer.Character
local root = char:FindFirstChild("HumanoidRootPart")
local hum = char:FindFirstChild("Humanoid")

for _, part in pairs(char:GetDescendants()) do
    if part:IsA("BasePart") and part.CanCollide then
        part.CanCollide = false
    end
end

if root and hum and BodyVel and BodyVel.Parent == root then
    local moveDir = hum.MoveDirection
    if moveDir.Magnitude > 0 then
        BodyVel.Velocity = moveDir * FlySpeed
    else
        BodyVel.Velocity = Vector3.zero
    end
elseif NoclipEnabled and root and not root:FindFirstChild("UltraFlyVelocity") then
    BodyVel = Instance.new("BodyVelocity")
    BodyVel.Name = "UltraFlyVelocity"
    BodyVel.Parent = root
    BodyVel.MaxForce = Vector3.new(1e9, 1e9, 1e9)
    BodyVel.Velocity = Vector3.zero
end
end

-- 8. HÀM AUTO RUN (ĐÃ SỬA LỖI)
local function AutoRunRoute(mode)
if IsRunning then
StatusLbl.Text = "⚠️ Đang chạy, hãy đợi!"
return
end

if #SavedPositions == 0 then 
    StatusLbl.Text = "⚠️ Chưa có điểm nào!"
    return 
end

IsRunning = true
local startIdx, endIdx, step = 1, #SavedPositions, 1
if mode == "DOWN" then 
    startIdx, endIdx, step = #SavedPositions, 1, -1 
end

task.spawn(function()
    for i = startIdx, endIdx, step do
        if not IsRunning then 
            StatusLbl.Text = "⏹️ Đã dừng bởi người dùng"
            break 
        end

        local char = LocalPlayer.Character
        if not char then 
            StatusLbl.Text = "❌ Nhân vật bị mất!"
            break 
        end

        local root = char:FindFirstChild("HumanoidRootPart")
        local hum = char:FindFirstChild("Humanoid")

        if not root or not hum then 
            StatusLbl.Text = "❌ Lỗi HumanoidRootPart!"
            break 
        end

        if hum.Health <= 0 then
            StatusLbl.Text = "❌ Nhân vật đã chết!"
            break
        end

        local targetPos = SavedPositions[i]
        StatusLbl.Text = string.format("🏃‍♂️ Đang chạy: %d/%d", i, #SavedPositions)

        local maxAttempts = 500
        local attempts = 0

        while (root.Position - targetPos.Position).Magnitude > 3 and attempts < maxAttempts do
            attempts = attempts + 1

            if not IsRunning then 
                StatusLbl.Text = "⏹️ Đã dừng"
                break 
            end

            char = LocalPlayer.Character
            if not char then break end

            root = char:FindFirstChild("HumanoidRootPart")
            hum = char:FindFirstChild("Humanoid")

            if not root or not hum or hum.Health <= 0 then 
                break 
            end

            local direction = (targetPos.Position - root.Position).Unit
            local distance = (root.Position - targetPos.Position).Magnitude

            if NoclipEnabled and BodyVel and BodyVel.Parent == root then
                local currentSpeed = math.min(AutoRunSpeed, distance * 10)
                BodyVel.Velocity = direction * currentSpeed
            else
                local step = math.min(AutoRunSpeed * 0.03, distance)
                root.CFrame = root.CFrame + (direction * step)
            end

            task.wait(0.03)
        end

        if attempts >= maxAttempts then
            StatusLbl.Text = "⚠️ Không thể đến điểm " .. i
            break
        end

        if BodyVel and BodyVel.Parent then 
            BodyVel.Velocity = Vector3.zero 
        end

        StatusLbl.Text = string.format("✅ Đã đến điểm %d/%d", i, #SavedPositions)
        task.wait(0.15)
    end

    IsRunning = false

    if char and root then
        StatusLbl.Text = "🎉 Hoàn thành lộ trình!"
        if BodyVel and BodyVel.Parent then 
            BodyVel.Velocity = Vector3.zero 
        end
    end
end)
end

-- 9. TẠO GIAO DIỆN
local ScreenGui = Instance.new("ScreenGui")
ScreenGui.Name = "UltraTool_v4"
ScreenGui.Parent = CoreGui
ScreenGui.ResetOnSpawn = false

local MainFrame = Instance.new("Frame")
MainFrame.Parent = ScreenGui
MainFrame.BackgroundColor3 = Color3.fromRGB(20, 20, 30)
MainFrame.Position = UDim2.new(0.5, -160, 0.5, -280)
MainFrame.Size = UDim2.new(0, 320, 0, 560)
MainFrame.Active = true
MainFrame.Draggable = true
Instance.new("UICorner", MainFrame).CornerRadius = UDim.new(0, 12)
local Stroke = Instance.new("UIStroke", MainFrame)
Stroke.Color = Color3.fromRGB(255, 0, 100)
Stroke.Thickness = 3

local Title = Instance.new("TextLabel")
Title.Parent = MainFrame
Title.Text = "🔥 ULTRA TOOL v4.2\nThịnh Cần Thơ Edition"
Title.Font = Enum.Font.GothamBlack
Title.TextColor3 = Color3.fromRGB(255, 255, 0)
Title.TextSize = 18
Title.Size = UDim2.new(1, -40, 0, 60)
Title.Position = UDim2.new(0, 10, 0, 5)
Title.BackgroundTransparency = 1
Title.TextXAlignment = Enum.TextXAlignment.Left
Title.TextWrapped = true

local CloseBtn = Instance.new("TextButton")
CloseBtn.Parent = MainFrame
CloseBtn.Text = "×"
CloseBtn.Font = Enum.Font.GothamBold
CloseBtn.TextColor3 = Color3.fromRGB(255, 80, 80)
CloseBtn.TextSize = 30
CloseBtn.BackgroundTransparency = 1
CloseBtn.Size = UDim2.new(0, 40, 0, 40)
CloseBtn.Position = UDim2.new(1, -40, 0, 0)
CloseBtn.MouseButton1Click:Connect(function()
IsRunning = false
task.wait(0.1)

if BodyVel then BodyVel:Destroy() end
if BarrierPart then BarrierPart:Destroy() end
if SteppedConnection then SteppedConnection:Disconnect() end
if RenderSteppedConnection then RenderSteppedConnection:Disconnect() end
if WallCheckConnection then WallCheckConnection:Disconnect() end
ScreenGui:Destroy()
end)

local yOffset = 70

local BtnNoclip = Instance.new("TextButton")
BtnNoclip.Parent = MainFrame
BtnNoclip.Text = "👻 NOCLIP: OFF"
BtnNoclip.Font = Enum.Font.GothamBold
BtnNoclip.BackgroundColor3 = Color3.fromRGB(60, 60, 70)
BtnNoclip.TextColor3 = Color3.fromRGB(200, 200, 200)
BtnNoclip.Size = UDim2.new(1, -20, 0, 40)
BtnNoclip.Position = UDim2.new(0, 10, 0, yOffset)
Instance.new("UICorner", BtnNoclip).CornerRadius = UDim.new(0, 8)
yOffset = yOffset + 50

local BtnWall = Instance.new("TextButton")
BtnWall.Parent = MainFrame
BtnWall.Text = "🧱 TƯỜNG SIÊU CHẶN: OFF"
BtnWall.Font = Enum.Font.GothamBold
BtnWall.BackgroundColor3 = Color3.fromRGB(60, 60, 70)
BtnWall.TextColor3 = Color3.fromRGB(200, 200, 200)
BtnWall.Size = UDim2.new(1, -20, 0, 40)
BtnWall.Position = UDim2.new(0, 10, 0, yOffset)
Instance.new("UICorner", BtnWall).CornerRadius = UDim.new(0, 8)
yOffset = yOffset + 50

local BtnSave = Instance.new("TextButton")
BtnSave.Parent = MainFrame
BtnSave.Text = "📍 LƯU VỊ TRÍ"
BtnSave.Font = Enum.Font.GothamBold
BtnSave.BackgroundColor3 = Color3.fromRGB(0, 200, 100)
BtnSave.TextColor3 = Color3.fromRGB(255, 255, 255)
BtnSave.Size = UDim2.new(1, -20, 0, 40)
BtnSave.Position = UDim2.new(0, 10, 0, yOffset)
Instance.new("UICorner", BtnSave).CornerRadius = UDim.new(0, 8)
yOffset = yOffset + 50

local BtnAutoRun = Instance.new("TextButton")
BtnAutoRun.Parent = MainFrame
BtnAutoRun.Text = "▶️ CHẠY TỰ ĐỘNG (UP)"
BtnAutoRun.Font = Enum.Font.GothamBold
BtnAutoRun.BackgroundColor3 = Color3.fromRGB(0, 150, 255)
BtnAutoRun.TextColor3 = Color3.fromRGB(255, 255, 255)
BtnAutoRun.Size = UDim2.new(0.48, 0, 0, 40)
BtnAutoRun.Position = UDim2.new(0, 10, 0, yOffset)
Instance.new("UICorner", BtnAutoRun).CornerRadius = UDim.new(0, 8)

local BtnAutoRunDown = Instance.new("TextButton")
BtnAutoRunDown.Parent = MainFrame
BtnAutoRunDown.Text = "◀️ CHẠY NGƯỢC (DOWN)"
BtnAutoRunDown.Font = Enum.Font.GothamBold
BtnAutoRunDown.BackgroundColor3 = Color3.fromRGB(255, 150, 0)
BtnAutoRunDown.TextColor3 = Color3.fromRGB(255, 255, 255)
BtnAutoRunDown.Size = UDim2.new(0.48, 0, 0, 40)
BtnAutoRunDown.Position = UDim2.new(0.52, 0, 0, yOffset)
Instance.new("UICorner", BtnAutoRunDown).CornerRadius = UDim.new(0, 8)
yOffset = yOffset + 50

local BtnStop = Instance.new("TextButton")
BtnStop.Parent = MainFrame
BtnStop.Text = "⏹️ DỪNG"
BtnStop.Font = Enum.Font.GothamBold
BtnStop.BackgroundColor3 = Color3.fromRGB(200, 60, 60)
BtnStop.TextColor3 = Color3.fromRGB(255, 255, 255)
BtnStop.Size = UDim2.new(1, -20, 0, 40)
BtnStop.Position = UDim2.new(0, 10, 0, yOffset)
Instance.new("UICorner", BtnStop).CornerRadius = UDim.new(0, 8)
yOffset = yOffset + 50

local StatusLbl = Instance.new("TextLabel")
StatusLbl.Parent = MainFrame
StatusLbl.Text = "✅ Sẵn sàng"
StatusLbl.Font = Enum.Font.SourceSansItalic
StatusLbl.TextColor3 = Color3.fromRGB(150, 255, 150)
StatusLbl.Size = UDim2.new(1, 0, 0, 25)
StatusLbl.Position = UDim2.new(0, 0, 0, yOffset)
StatusLbl.BackgroundTransparency = 1
StatusLbl.TextSize = 14
yOffset = yOffset + 30

local ScrollList = Instance.new("ScrollingFrame")
ScrollList.Parent = MainFrame
ScrollList.BackgroundColor3 = Color3.fromRGB(35, 35, 45)
ScrollList.Position = UDim2.new(0, 10, 0, yOffset)
ScrollList.Size = UDim2.new(1, -20, 1, -(yOffset + 10))
ScrollList.ScrollBarThickness = 6
Instance.new("UICorner", ScrollList).CornerRadius = UDim.new(0, 8)
local UIListLayout = Instance.new("UIListLayout")
UIListLayout.Parent = ScrollList
UIListLayout.Padding = UDim.new(0, 5)

local function UpdateList()
for _, child in pairs(ScrollList:GetChildren()) do
if child:IsA("Frame") then
child:Destroy()
end
end

for i, pos in ipairs(SavedPositions) do
    local Row = Instance.new("Frame")
    Row.Parent = ScrollList
    Row.Size = UDim2.new(1, -6, 0, 40)
    Row.BackgroundColor3 = Color3.fromRGB(50, 50, 60)
    Instance.new("UICorner", Row).CornerRadius = UDim.new(0, 6)

    local TPBtn = Instance.new("TextButton")
    TPBtn.Parent = Row
    TPBtn.Text = string.format("  %d. Điểm %d", i, i)
    TPBtn.Size = UDim2.new(1, -45, 1, 0)
    TPBtn.BackgroundTransparency = 1
    TPBtn.TextColor3 = Color3.fromRGB(255, 255, 255)
    TPBtn.Font = Enum.Font.GothamBold
    TPBtn.TextXAlignment = Enum.TextXAlignment.Left
    TPBtn.TextSize = 14
    TPBtn.MouseButton1Click:Connect(function()
        if IsRunning then 
            StatusLbl.Text = "⚠️ Đang chạy, không thể TP!"
            return 
        end
        if LocalPlayer.Character and LocalPlayer.Character:FindFirstChild("HumanoidRootPart") then
            LocalPlayer.Character.HumanoidRootPart.CFrame = pos
            StatusLbl.Text = "⚡ TP đến điểm " .. i
        end
    end)

    local DelBtn = Instance.new("TextButton")
    DelBtn.Parent = Row
    DelBtn.Text = "🗑️"
    DelBtn.Size = UDim2.new(0, 40, 1, 0)
    DelBtn.Position = UDim2.new(1, -40, 0, 0)
    DelBtn.BackgroundColor3 = Color3.fromRGB(200, 60, 60)
    DelBtn.TextColor3 = Color3.fromRGB(255, 255, 255)
    DelBtn.Font = Enum.Font.GothamBold
    DelBtn.TextSize = 16
    Instance.new("UICorner", DelBtn).CornerRadius = UDim.new(0, 6)
    DelBtn.MouseButton1Click:Connect(function()
        if IsRunning then 
            StatusLbl.Text = "⚠️ Đang chạy, không thể xóa!"
            return 
        end
        table.remove(SavedPositions, i)
        UpdateList()
        StatusLbl.Text = "🗑️ Đã xóa điểm " .. i
    end)
end

ScrollList.CanvasSize = UDim2.new(0, 0, 0, #SavedPositions * 45)
if not IsRunning then
    StatusLbl.Text = string.format("📍 Đã lưu: %d điểm", #SavedPositions)
end
end

BtnNoclip.MouseButton1Click:Connect(function()
NoclipEnabled = not NoclipEnabled
local char = LocalPlayer.Character
local root = char and char:FindFirstChild("HumanoidRootPart")

if NoclipEnabled then
    BtnNoclip.Text = "👻 NOCLIP: ON"
    BtnNoclip.BackgroundColor3 = Color3.fromRGB(0, 255, 100)
    BtnNoclip.TextColor3 = Color3.fromRGB(0, 0, 0)

    if root then
        if root:FindFirstChild("UltraFlyVelocity") then 
            root.UltraFlyVelocity:Destroy() 
        end
        BodyVel = Instance.new("BodyVelocity")
        BodyVel.Name = "UltraFlyVelocity"
        BodyVel.Parent = root
        BodyVel.MaxForce = Vector3.new(1e9, 1e9, 1e9)
        BodyVel.Velocity = Vector3.zero
    end

    if not SteppedConnection then
        SteppedConnection = RunService.Stepped:Connect(HandleNoclip)
    end

    StatusLbl.Text = "✅ Noclip đã BẬT"
else
    BtnNoclip.Text = "👻 NOCLIP: OFF"
    BtnNoclip.BackgroundColor3 = Color3.fromRGB(60, 60, 70)
    BtnNoclip.TextColor3 = Color3.fromRGB(200, 200, 200)

    if root and root:FindFirstChild("UltraFlyVelocity") then
        root.UltraFlyVelocity:Destroy()
    end
    BodyVel = nil

    if SteppedConnection then
        SteppedConnection:Disconnect()
        SteppedConnection = nil
    end

    StatusLbl.Text = "⚠️ Noclip đã TẮT"
end
end)

BtnWall.MouseButton1Click:Connect(function()
WallEnabled = not WallEnabled

if WallEnabled then
    BtnWall.Text = "🧱 TƯỜNG SIÊU CHẶN: ON"
    BtnWall.BackgroundColor3 = Color3.fromRGB(255, 0, 100)
    BtnWall.TextColor3 = Color3.fromRGB(255, 255, 255)

    CreateWall()

    if not WallCheckConnection then
        WallCheckConnection = RunService.Heartbeat:Connect(EnforceWallCollision)
    end

    StatusLbl.Text = "✅ Tường SIÊU CHẶN đã dựng!"
else
    BtnWall.Text = "🧱 TƯỜNG SIÊU CHẶN: OFF"
    BtnWall.BackgroundColor3 = Color3.fromRGB(60, 60, 70)
    BtnWall.TextColor3 = Color3.fromRGB(200, 200, 200)

    if BarrierPart then 
        BarrierPart:Destroy() 
        BarrierPart = nil 
    end

    if WallCheckConnection then
        WallCheckConnection:Disconnect()
        WallCheckConnection = nil
    end

    StatusLbl.Text = "⚠️ Tường đã phá"
end
end)

BtnSave.MouseButton1Click:Connect(function()
if IsRunning then
StatusLbl.Text = "⚠️ Đang chạy, không thể lưu!"
return
end

if LocalPlayer.Character and LocalPlayer.Character:FindFirstChild("HumanoidRootPart") then
    table.insert(SavedPositions, LocalPlayer.Character.HumanoidRootPart.CFrame)
    UpdateList()
    StatusLbl.Text = "✅ Đã lưu điểm " .. #SavedPositions
else
    StatusLbl.Text = "⚠️ Không tìm thấy nhân vật!"
end
end)

BtnAutoRun.MouseButton1Click:Connect(function()
AutoRunRoute("UP")
end)

BtnAutoRunDown.MouseButton1Click:Connect(function()
AutoRunRoute("DOWN")
end)

BtnStop.MouseButton1Click:Connect(function()
IsRunning = false
if BodyVel and BodyVel.Parent then
BodyVel.Velocity = Vector3.zero
end
StatusLbl.Text = "⏹️ Đã dừng lại"
end)

UpdateList()
StatusLbl.Text = "🚀 Ultra Tool v4.2 sẵn sàng!"

print("=== ULTRA TOOL v4.2 - FIXED =")
print("✅ Auto Run: ĐÃ SỬA LỖI")
print("✅ Noclip: Hoạt động")
print("✅ Tường Siêu Chặn: Chống Noclip")
print("✅ Tốc độ: 80 studs/s")
print("==============================")
