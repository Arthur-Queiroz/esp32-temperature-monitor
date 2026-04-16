import { Module } from '@nestjs/common';
import { PrismaModule } from './prisma/prisma.module';
import { TemperatureModule } from './temperature/temperature.module';

@Module({
  imports: [PrismaModule, TemperatureModule],
})
export class AppModule {}
